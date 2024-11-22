#include "cert_info_fetcher.h"

#include <QRegularExpression>
#include <QTimeZone>

#include <lib/core/finalize.h>
#include <lib/core/parser_stream.h>
#include <lib/core/std_tools.h>

#include "crypto_context_provider.h"
#include "mutex.h"
#include "tools.h"

using namespace std;

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

struct GetCertCtxResult {
    Wrapper<PCCERT_CONTEXT> certCtx;
    CryptoContext cryptoCtx;
};

/// Открытие контекста сертификата по имени, псевдониму или ID
GetCertCtxResult getCertCtx(const ContextPtr& ctx, const CertInfoFetcher::Opts& opts, const QString& keyName)
{
    // попытка загрузить сертификат из хранилища сертификатов
    auto cert = loadCertFromStore(opts.config, keyName);
    if (cert.isNotEmpty())
        return {
            .certCtx = cert,
        };

    // если не удалось, открываем ключевой контейнер и получаем сертификат из него
    auto prov = opts.cryptoContextProvider->openByName(ctx, keyName);

    return {
        .certCtx = getCertCtxFromProv(prov.hProv, prov.keySpec),
        .cryptoCtx = prov,
    };
}

/// требуется ли PIN для доступа к ключу
bool hasPin(CryptoContext cryptoCtx)
{
    if (cryptoCtx.hProv.isEmpty())
        return false;
    auto pinInfo = getPinInfo(*cryptoCtx.hProv);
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

// Парсинг бинарной строки блоба в объект X500Name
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
        auto lock = opts.mutex->getLock();

        // открываем контекст сертификата
        auto certCtxResult = getCertCtx(ctx, opts, certAlias);

        auto prov = certCtxResult.cryptoCtx;
        auto cert = certCtxResult.certCtx;
        auto ci = (*cert)->pCertInfo;

        // переворачиваем серийный номер для отображения, в соответствии с правилами отображения в КриптоПРО
        auto serial = blobToBytes(ci->SerialNumber);
        std::reverse(serial.begin(), serial.end());

        // формируем ответ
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
