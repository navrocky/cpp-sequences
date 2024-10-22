#include "cert_info_fetcher.h"

#include <QRegularExpression>
#include <QTimeZone>

#include <lib/core/finalize.h>
#include <lib/core/parser_stream.h>
#include <lib/core/std_tools.h>

#include "mutex.h"
#include "tools.h"

using namespace std;

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

struct GetCertCtxResult {
    Wrapper<PCCERT_CONTEXT> certCtx;
    CryptoContextProvider::ProviderInfoWrapper provider;
};

GetCertCtxResult getCertCtx(const ContextPtr& ctx, const CertInfoFetcher::Opts& opts, const QString& certAlias)
{
    auto cert = loadCertFromStore(opts.config, certAlias);
    if (cert.isNotEmpty())
        return {
            .certCtx = cert,
        };

    auto prov = opts.cryptoContextProvider->createByName(ctx, certAlias);

    HCRYPTKEY hKey;
    if (!CryptGetUserKey((*prov).hProv, (*prov).keySpec, &hKey))
        throw CPCSPException("<93d2f709>");
    finalize { CryptDestroyKey(hKey); };

    DWORD certSize;

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, nullptr, &certSize, 0))
        throw CPCSPException("<08a68c9c>");

    std::vector<BYTE> body(certSize, 0);

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, body.data(), &certSize, 0))
        throw CPCSPException("<91e001a9>");

    auto certCtx = CertCreateCertificateContext(Encoding, body.data(), body.size());
    if (!certCtx)
        throw CPCSPException("<20bb7552> Cannot create cert context");

    return {
        .certCtx = wrap(certCtx,
            [](PCCERT_CONTEXT ctx) {
                if (!CertFreeCertificateContext(ctx))
                    throw CPCSPException("<432e9082>");
            }),
        .provider = prov,
    };
}

bool hasPin(CryptoContextProvider::ProviderInfoWrapper provider)
{
    if (provider.isEmpty())
        return false;
    DWORD pinInfoSize;
    CRYPT_PIN_INFO pinInfo;
    if (!CryptGetProvParam(provider->hProv, PP_PIN_INFO, 0, &pinInfoSize, 0))
        throw CPCSPException(Core::StdError::InternalError, QString("<058d83b2>"));
    if (pinInfoSize != sizeof(pinInfo))
        throw Core::InternalErrorException("<25c3c271>");
    if (!CryptGetProvParam(provider->hProv, PP_PIN_INFO, (BYTE*)&pinInfo, &pinInfoSize, 0))
        throw CPCSPException(Core::StdError::InternalError, QString("<571774b9>"));
    return pinInfo.type != CRYPT_PIN_CLEAR;
}

}

CertInfoFetcher::CertInfoFetcher(const Opts& opts)
    : opts(opts)
{
}

QByteArray blobToBytes(const CRYPT_INTEGER_BLOB& b) { return QByteArray((const char*)b.pbData, b.cbData); }

QDateTime fileTimeToDateTime(const FILETIME& t)
{
    SYSTEMTIME st;
    if (!FileTimeToSystemTime(&t, &st))
        throw CPCSPException("<80ed4383>");
    return QDateTime(
        QDate(st.wYear, st.wMonth, st.wDay), QTime(st.wHour, st.wMinute, st.wSecond, st.wMilliseconds), Qt::UTC);
}

QString getName(PCCERT_CONTEXT ctx, DWORD flags)
{
    const auto type = CERT_NAME_RDN_TYPE;
    auto size = CertGetNameString(ctx, type, flags, nullptr, nullptr, 0);
    QByteArray ba(size, 0);
    CertGetNameString(ctx, type, flags, nullptr, ba.data(), size);
    return QString::fromUtf8(ba);
}

QString getCertName(DWORD certEncodingType, CERT_NAME_BLOB& name, DWORD strType)
{
    auto size = CertNameToStr(certEncodingType, &name, strType, nullptr, 0);
    QByteArray ba(size, 0);
    CertNameToStr(certEncodingType, &name, strType, ba.data(), size);
    return QString::fromUtf8(ba);
}

QString parseKey(Core::ParserStream& s)
{
    auto ident = s.readString([](QChar ch) { return ch != "="; }).trimmed();
    if (ident.isEmpty())
        s.throwError("<7c285b98> Identifier required");
    return ident;
}

optional<QString> parseQuotedValue(Core::ParserStream& s)
{
    if (!s.tryToken("\""))
        return nullopt;
    QString res;
    while (true) {
        if (s.tryToken("\"\"")) {
            res += "\"";
            continue;
        }
        auto ch = s.getNextChar();
        if (!ch)
            s.throwError("<f524756a> Closing '\"' expected");
        if (*ch == '\"')
            return res;
        res += *ch;
    }
}

QString parseValue(Core::ParserStream& s)
{
    auto v = parseQuotedValue(s);
    if (v)
        return *v;
    return s.readString(
        [](auto ch) { return ch != ","; }).trimmed();
}

optional<pair<QString, QString>> parseNamePair(Core::ParserStream& s)
{
    auto ident = parseKey(s);
    s.skipSpaces();
    if (!s.tryToken("="))
        s.throwError("<9d0a1268> '=' expected");
    s.skipSpaces();
    auto value = parseValue(s);
    return optional(pair<QString, QString>(ident, value));
}

std::vector<std::pair<QString, QString>> parseX500Name(const QString& name)
{
    vector<pair<QString, QString>> res;
    Core::ParserStream s(name);
    while (true) {
        s.skipSpaces();
        if (s.isFinished())
            break;
        auto pair = parseNamePair(s);
        if (!pair)
            break;
        res.push_back(*pair);
        s.skipSpaces();
        if (s.isFinished())
            break;
        if (!s.tryToken(","))
            s.throwError("<39b193ec> ',' expected");
    }
    return res;

    // return name.split(",") >> mapToVector([](const QString& p) {
    //     auto m = NAME_PART_KEY_VALUE_RX->match(p);
    //     if (!m.hasMatch())
    //         throw Core::InternalErrorException(QString("<d6aaf157> Invalid part of name: %1").arg(p));
    //     return std::pair<QString, QString>(m.captured(1).trimmed(), m.captured(2).trimmed());
    // });
}

// Парсинг строки вида: O="LLC ""RNDSOFT""", OU = development team,
X500Name getX500Name(DWORD certEncodingType, CERT_NAME_BLOB& name)
{
    auto withNames = parseX500Name(getCertName(certEncodingType, name, CERT_X500_NAME_STR));
    auto withOids = parseX500Name(getCertName(certEncodingType, name, CERT_OID_NAME_STR));
    if (withNames.size() != withOids.size())
        throw Core::InternalErrorException("<12ab3ff4>");
    X500Name res;
    for (size_t i = 0; i < withNames.size(); i++) {
        res.push_back(X500NamePart {
            .oid = withOids[i].first,
            .name = withNames[i].first,
            .value = withNames[i].second,
        });
    }
    return res;
}

CertInfoFetcher::Info CertInfoFetcher::get(const ContextPtr& ctx, const QString& certAlias) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.m->getLock();
        auto certCtxResult = getCertCtx(ctx, opts, certAlias);
        auto prov = certCtxResult.provider;
        auto cert = certCtxResult.certCtx;
        auto ci = (*cert)->pCertInfo;

        auto serial = blobToBytes(ci->SerialNumber);
        std::reverse(serial.begin(), serial.end());
        return Info {
            .signatureAlgOid = ci->SignatureAlgorithm.pszObjId,
            .notBefore = fileTimeToDateTime(ci->NotBefore),
            .notAfter = fileTimeToDateTime(ci->NotAfter),
            .subject = getCertName((*cert)->dwCertEncodingType, ci->Subject, CERT_X500_NAME_STR),
            .subjectName = getX500Name((*cert)->dwCertEncodingType, ci->Subject),
            .issuer = getCertName((*cert)->dwCertEncodingType, ci->Issuer, CERT_X500_NAME_STR),
            .issuerName = getX500Name((*cert)->dwCertEncodingType, ci->Issuer),
            .serial = serial,
            .body = QByteArray((const char*)(*cert)->pbCertEncoded, (*cert)->cbCertEncoded),
            .hasPin = hasPin(prov),
        };
    });
}

}
}

bool CertInfoFetcher::Info::operator==(const Info& other) const
{
    return other.signatureAlgOid == signatureAlgOid && other.body == body && other.issuer == issuer
        && other.subject == subject && other.notAfter == notAfter && other.notBefore == notBefore;
}

}
