#include "tools.h"

#include <vector>

#include <QDebug>
#include <QLoggingCategory>
#include <QRegularExpression>
#include <QTextCodec>

#include <cpcsp/CSP_WinDef.h>

#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
#include <lib/core/finalize.h>
#include <lib/core/parser_stream.h>

#include "config.h"
#include "key_containers_file_store.h"
#include "pin_blocker.h"
#include "removable_key_containers.h"

using namespace std;

namespace Crypto {
namespace CryptoPro {
namespace Impl {

// namespace {
// Q_LOGGING_CATEGORY(log, "Crypto::CryptoPro::Impl::Tools")
// }

QString getLastErrorMsg()
{
    auto errorCode = GetLastError();
    LPVOID lpMsgBuf = nullptr;
    FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
        errorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPTSTR)&lpMsgBuf, 0, nullptr);
    if (!lpMsgBuf)
        return QString("");
    finalize { LocalFree(lpMsgBuf); };

    QTextCodec* codec = QTextCodec::codecForName("CP1251");
    QString res = codec->toUnicode((const char*)lpMsgBuf).trimmed();
    return res;
}

CPCSPException::CPCSPException(const QString& type, const QString& msg)
    : Core::Exception(type, QString("%1: %2 (%3)").arg(msg, getLastErrorMsg()).arg(GetLastError()))
{
}

CPCSPException::CPCSPException(const QString& msg)
    : CPCSPException(Core::StdError::InternalError, msg)
{
}

PCCERT_CONTEXT findCertBySerial(HCERTSTORE store, const QByteArray& serial)
{
    auto reversedSerial = serial;
    std::reverse(reversedSerial.begin(), reversedSerial.end());
    PCCERT_CONTEXT ctx = nullptr;
    while ((ctx = CertEnumCertificatesInStore(store, ctx))) {
        auto sn = ctx->pCertInfo->SerialNumber;
        if (sn.cbData == (DWORD)reversedSerial.size()
            && memcmp(sn.pbData, reversedSerial.data(), reversedSerial.size()) == 0) {
            return ctx;
        }
    }
    return nullptr;
}

Wrapper<PCCERT_CONTEXT> loadCertFromStore(const ConfigNNPtr& config, const QString& certAlias)
{
    // если не указано хранилище в конфиге - ничего не возвращаем
    if (!config->certStore)
        return Wrapper<PCCERT_CONTEXT>();
    auto certStoreConfig = config->certStore;

    // поиск сертификата в конфиге
    auto certConfig = certStoreConfig->findCertByName(certAlias);
    if (!certConfig)
        return Wrapper<PCCERT_CONTEXT>();

    // определяем флаги хранилища по типу
    DWORD flags = CERT_STORE_OPEN_EXISTING_FLAG | CERT_STORE_READONLY_FLAG;
    switch (certStoreConfig->type) {
        case CertStoreType::System:
            flags |= CERT_SYSTEM_STORE_LOCAL_MACHINE;
            break;
        case CertStoreType::User:
            flags |= CERT_SYSTEM_STORE_CURRENT_USER;
            break;
    }

    // открываем хранилище сертификатов
    std::vector<wchar_t> certStoreName(certStoreConfig->name.size() + 1);
    certStoreName[certStoreConfig->name.size()] = 0;
    certStoreConfig->name.toWCharArray(certStoreName.data());

    auto hCertStore = CertOpenStore(CERT_STORE_PROV_SYSTEM, 0, 0, flags, certStoreName.data());
    if (hCertStore == 0)
        throw CPCSPException("<24e56278> Cannot open cert store");
    auto certStore = wrap(hCertStore, [](auto h) {
        if (!CertCloseStore(h, 0))
            throw CPCSPException("<0f6cb170>");
    });

    // ищем сертификат по серийному номеру, указанному в конфиге
    auto certCtx = findCertBySerial(hCertStore, certConfig->serial);
    if (!certCtx)
        throw Core::NotFoundException(QObject::tr("<d102f4a5> Not found cert by serial with name: %1").arg(certAlias));
    return wrap(certCtx, [certStore](PCCERT_CONTEXT ctx) {
        if (!CertFreeCertificateContext(ctx))
            throw CPCSPException("<e5142f7b>");
    });
}

Data getCertDataFromProv(HCRYPTPROV hProv, DWORD keySpec)
{
    // получение публичного ключа из крипто-контекста
    HCRYPTKEY hKey;
    if (!CryptGetUserKey(hProv, keySpec, &hKey))
        throw CPCSPException("<93d2f709>");
    finalize { CryptDestroyKey(hKey); };

    // взятие сертификата из ключа
    return getCryptFuncResultData(
        [&](auto data, auto dataLen) { return CryptGetKeyParam(hKey, KP_CERTIFICATE, data, dataLen, 0); },
        "<08a68c9c>");
}

Wrapper<PCCERT_CONTEXT> getCertCtxFromProv(const Wrapper<HCRYPTPROV>& hProv, DWORD keySpec)
{
    auto body = getCertDataFromProv(*hProv, keySpec);

    auto certCtx = CertCreateCertificateContext(Encoding, (BYTE*)body.data(), body.size());
    if (!certCtx)
        throw CPCSPException(QObject::tr("<20bb7552> Cannot create cert context"));

    return wrap(certCtx, [hProv](auto ctx) {
        if (!CertFreeCertificateContext(ctx))
            throw CPCSPException("<432e9082>");
    });
}

DWORD keyTypeToSpec(const QString& certAlias, const QString& type)
{
    if (type.isEmpty()) {
        return AT_KEYEXCHANGE;
    } else if (type == "exchange") {
        return AT_KEYEXCHANGE;
    } else if (type == "signature") {
        return AT_SIGNATURE;
    } else {
        throw Core::InternalErrorException(
            QObject::tr("<91cb937a> Unknown key type=%1 for alias=%2. Valid types: exchange, signature")
                .arg(type, certAlias));
    }
}

QString getContainerFullName(const QString& group, const QString& name)
{
    return group.isEmpty() ? name : QString("%1/%2").arg(group, name);
}

Data getCryptFuncResultData(const std::function<bool(BYTE*, DWORD*)>& func, const QString& errorMessage)
{
    DWORD dataLen = 0;
    if (!func(nullptr, &dataLen))
        throw CPCSPException(errorMessage);
    Data res(dataLen, 0);

    static_assert(sizeof(BYTE) == sizeof(char));

    if (!func((BYTE*)res.data(), &dataLen))
        throw CPCSPException(errorMessage);
    return res;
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
    return s.readString([](auto ch) { return ch != ","; }).trimmed();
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
}

CRYPT_PIN_INFO getPinInfo(HCRYPTPROV prov)
{
    DWORD pinInfoSize;
    CRYPT_PIN_INFO pinInfo;
    if (!CryptGetProvParam(prov, PP_PIN_INFO, 0, &pinInfoSize, 0))
        throw CPCSPException(Core::StdError::InternalError, QString("<aed026f0>"));
    if (pinInfoSize != sizeof(pinInfo))
        throw Core::InternalErrorException("<d8b2cd0c>");
    if (!CryptGetProvParam(prov, PP_PIN_INFO, (BYTE*)&pinInfo, &pinInfoSize, 0))
        throw CPCSPException(Core::StdError::InternalError, QString("<f7801367>"));
    return pinInfo;
}

void checkCertificateValidityPeriod(PCCERT_CONTEXT ctx)
{
    auto ci = ctx->pCertInfo;
    auto now = QDateTime::currentDateTime();
    auto notBefore = fileTimeToDateTime(ci->NotBefore);
    auto notAfter = fileTimeToDateTime(ci->NotAfter);
    if (now < notBefore)
        throw Core::InternalErrorException(
            QObject::tr("<6e549b94> Certificate is not valid yet (not before %1)").arg(notBefore.toString()));
    if (now > notAfter)
        throw Core::InternalErrorException(
            QObject::tr("<7443a2d3> Certificate already invalid (not after %1)").arg(notAfter.toString()));
}

QString chainValidationErrorToString(HRESULT dwError)
{
    switch (dwError) {
        case TRUST_E_CERT_SIGNATURE:
            return "The signature of the certificate cannot be verified";
        case CRYPT_E_REVOKED:
            return "The certificate or signature has been revoked";
        case CERT_E_UNTRUSTEDROOT:
            return "A certification chain processed correctly but terminated in a root certificate that is not trusted "
                   "by the trust provider";
        case CERT_E_UNTRUSTEDTESTROOT:
            return "The root certificate is a testing certificate, and policy settings disallow test certificates";
        case CERT_E_CHAINING:
            return "A chain of certificates was not correctly created";
        case CERT_E_WRONG_USAGE:
            return "The certificate is not valid for the requested usage";
        case CERT_E_EXPIRED:
            return "A required certificate is not within its validity period";
        case TRUST_E_BASIC_CONSTRAINTS:
            return "The basic constraints of the certificate are not valid, or they are missing";
        case CERT_E_CRITICAL:
            return "The certificate is being used for a purpose other than the purpose specified by its CA";
        case CERT_E_VALIDITYPERIODNESTING:
            return "The validity periods of the certification chain do not nest correctly";
        case CRYPT_E_NO_REVOCATION_CHECK:
            return "The revocation function was unable to check revocation for the certificate";
        case CRYPT_E_REVOCATION_OFFLINE:
            return "The revocation function was unable to check revocation because the revocation server was offline";
        default:
            return "Unknown error";
    }
}

void verifyCertificateChain(PCCERT_CONTEXT certCtx)
{
    CERT_CHAIN_PARA chainPara;
    PCCERT_CHAIN_CONTEXT pChainContext = NULL;
    ZeroMemory(&chainPara, sizeof(chainPara));
    chainPara.cbSize = sizeof(chainPara);

    // Получаем цепочку сертификатов
    if (!CertGetCertificateChain(0, certCtx, nullptr, 0, &chainPara,
            CERT_CHAIN_CACHE_END_CERT | CERT_CHAIN_REVOCATION_CHECK_CHAIN, nullptr, &pChainContext))
        throw CPCSPException("<28347127> Cannot get certificate chain");
    finalize { CertFreeCertificateChain(pChainContext); };

    // Проверяем цепочку сертификатов
    CERT_CHAIN_POLICY_PARA policyPara;
    ZeroMemory(&policyPara, sizeof(policyPara));
    policyPara.cbSize = sizeof(policyPara);

    CERT_CHAIN_POLICY_STATUS policyStatus;
    ZeroMemory(&policyStatus, sizeof(policyStatus));
    policyStatus.cbSize = sizeof(policyStatus);

    if (!CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_BASE, pChainContext, &policyPara, &policyStatus))
        throw CPCSPException("<e6db26a5> Certificates chain verification error");

    if (policyStatus.dwError) {
        throw CPCSPException(
            QString("<8e92ce0d> Certificates chain verification error (chainIndex=%1, elementIndex=%2): %3")
                .arg(policyStatus.lChainIndex)
                .arg(policyStatus.lElementIndex)
                .arg(chainValidationErrorToString(policyStatus.dwError)));
    }
}

QDateTime fileTimeToDateTime(const FILETIME& t)
{
    SYSTEMTIME st;
    if (!FileTimeToSystemTime(&t, &st))
        throw CPCSPException("<80ed4383>");
    return QDateTime(
        QDate(st.wYear, st.wMonth, st.wDay), QTime(st.wHour, st.wMinute, st.wSecond, st.wMilliseconds), Qt::UTC);
}

QString getCertName(DWORD certEncodingType, CERT_NAME_BLOB& name, DWORD strType)
{
    auto size = CertNameToStr(certEncodingType, &name, strType, nullptr, 0);
    QByteArray ba(size, 0);
    CertNameToStr(certEncodingType, &name, strType, ba.data(), size);
    return QString::fromUtf8(ba);
}

void addAuditAttrsFromProv(const ContextPtr& ctx, const CryptoContext& cryptoCtx, PCCERT_CONTEXT certCtx)
{
    if (!cryptoCtx.certId.isEmpty()) {
        Audit::addAttrsToContext(ctx, { AUDIT_ATTR(Audit::CommonAttrs::CERT_ID_ATTR, cryptoCtx.certId) });
    }
    if (!cryptoCtx.certName.isEmpty()) {
        Audit::addAttrsToContext(ctx, { AUDIT_ATTR(Audit::CommonAttrs::CERT_NAME_ATTR, cryptoCtx.certName) });
    }
    if (certCtx) {
        auto subject = getCertName(certCtx->dwCertEncodingType, certCtx->pCertInfo->Subject, CERT_X500_NAME_STR);
        Audit::addAttrsToContext(ctx, { AUDIT_ATTR(Audit::CommonAttrs::CERT_SUBJECT_ATTR, subject) });
    }
}

QString getContainerPath(const QString& keyStore, const QString& certAlias)
{
    return QString("\\\\.\\%1\\%2").arg(keyStore, certAlias);
}

struct KeyUsageInfo {
    CertKeyUsage keyUsage;
    const char* name;
    int flag;
};

#define KEY_USAGE_INFO(name) { CertKeyUsage::name, #name, CERT_##name##_KEY_USAGE }

std::vector<KeyUsageInfo> getAllKeyUsages()
{
    return {
        KEY_USAGE_INFO(DATA_ENCIPHERMENT),
        KEY_USAGE_INFO(DIGITAL_SIGNATURE),
        KEY_USAGE_INFO(KEY_AGREEMENT),
        KEY_USAGE_INFO(KEY_CERT_SIGN),
        KEY_USAGE_INFO(KEY_ENCIPHERMENT),
        KEY_USAGE_INFO(NON_REPUDIATION),
        KEY_USAGE_INFO(OFFLINE_CRL_SIGN),
    };
}

Q_GLOBAL_STATIC_WITH_ARGS(std::vector<KeyUsageInfo>, allKeyUsages, (getAllKeyUsages()))

KeyUsageInfo* getInfoByKeyUsage(CertKeyUsage ku)
{
    auto allKU = allKeyUsages;
    auto it = find_if(allKU->begin(), allKU->end(), [&](const KeyUsageInfo& it) { return it.keyUsage == ku; });
    return it != allKU->end() ? &(*it) : nullptr;
}

QString getSupportedKeyUsages(int keyUsage)
{
    QStringList sl;
    for (const auto& ku : *allKeyUsages) {
        if ((keyUsage & ku.flag) != 0) {
            sl.append(ku.name);
        }
    }
    return sl.join(",");
}

void checkCertificateKeyUsage(PCERT_INFO certInfo, const std::set<CertKeyUsage>& flags)
{
    int keyUsage = 0;
    if (!CertGetIntendedKeyUsage(Encoding, certInfo, (BYTE*)&keyUsage, sizeof(keyUsage))) {
        if (GetLastError() == 0) {
            // нет расширения KeyUsage, значит ничто не ограничивает ключ
            return;
        }
        throw CPCSPException("<703cd9cb> Cannot get certificate intended key usage");
    }
    for (const auto& requiredKU : flags) {
        auto info = getInfoByKeyUsage(requiredKU);
        if (!info)
            continue;
        if ((keyUsage & info->flag) == 0)
            throw Core::InvalidOperationException(
                QString("<5c5f83f1> Certificate does not support the requested key usage: %1. Supported methods: %2")
                    .arg(info->name, getSupportedKeyUsages(keyUsage)));
    }
}

namespace {
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, fqcnNameRx, ("^\\\\\\\\.\\\\([^\\\\]+)\\\\(.+)$"));
}

ParsedFqcnName parseFqcnName(const QString& fqcnName)
{
    auto m = fqcnNameRx->match(fqcnName);
    if (!m.hasMatch())
        throw Core::InternalErrorException(QString("<8a09791e> Invalid FQCN name: %1").arg(fqcnName));
    return ParsedFqcnName {
        .storage = m.captured(1),
        .keyName = m.captured(2),
    };
}
}
}
}
