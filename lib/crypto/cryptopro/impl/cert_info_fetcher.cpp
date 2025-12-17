#include "cert_info_fetcher.h"

#include <QMetaType>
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
    return getFromContextCache(ctx, "cert_ctx_cache", keyName, [&] {
        // попытка загрузить сертификат из хранилища сертификатов
        auto cert = loadCertFromStore(opts.config, keyName);
        if (cert.isNotEmpty())
            return GetCertCtxResult {
                .certCtx = cert,
            };

        // если не удалось, открываем ключевой контейнер и получаем сертификат из него
        auto prov = opts.cryptoContextProvider->openByName(ctx, keyName);

        return GetCertCtxResult {
            .certCtx = getCertCtxFromProv(prov.hProv, prov.keySpec),
            .cryptoCtx = prov,
        };
    });
}

/// требуется ли PIN для доступа к ключу
bool hasPin(CryptoContext cryptoCtx)
{
    if (cryptoCtx.hProv.isEmpty())
        return false;
    auto pinInfo = getPinInfo(*cryptoCtx.hProv);
    return pinInfo.type != CRYPT_PIN_CLEAR;
}

QByteArray blobToBytes(const CRYPT_INTEGER_BLOB& b) { return QByteArray((const char*)b.pbData, b.cbData); }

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

CertInfoFetcher::Info getCertInfo(PCCERT_CONTEXT cert, bool hasPin)
{
    auto ci = cert->pCertInfo;
    // переворачиваем серийный номер для отображения, в соответствии с правилами отображения в КриптоПРО
    auto serial = blobToBytes(ci->SerialNumber);
    std::reverse(serial.begin(), serial.end());

    // формируем ответ
    return CertInfoFetcher::Info {
        .signatureAlgOid = ci->SignatureAlgorithm.pszObjId,
        .notBefore = fileTimeToDateTime(ci->NotBefore),
        .notAfter = fileTimeToDateTime(ci->NotAfter),
        .subject = getCertName(cert->dwCertEncodingType, ci->Subject, CERT_X500_NAME_STR),
        .subjectName = getX500Name(cert->dwCertEncodingType, ci->Subject),
        .issuer = getCertName(cert->dwCertEncodingType, ci->Issuer, CERT_X500_NAME_STR),
        .issuerName = getX500Name(cert->dwCertEncodingType, ci->Issuer),
        .serial = serial,
        .body = QByteArray((const char*)cert->pbCertEncoded, cert->cbCertEncoded),
        .hasPin = hasPin,
    };
}

}

CertInfoFetcher::CertInfoFetcher(const Opts& opts)
    : opts(opts)
{
}

CertInfoFetcher::Info CertInfoFetcher::getByData(const ContextPtr& ctx, const QByteArray& cert) const
{
    // открываем контекст сертификата по данным сертификата
    auto certCtx = CertCreateCertificateContext(Encoding, (const BYTE*)cert.data(), cert.size());
    finalize
    {
        if (!CertFreeCertificateContext(certCtx))
            throw CPCSPException("<13b1d910>");
    };
    return getCertInfo(certCtx, false);
}

CertInfoFetcher::Info CertInfoFetcher::get(const ContextPtr& ctx, const QString& certAlias) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.mutex->getLock();

        // открываем контекст сертификата
        auto certCtxResult = getCertCtx(ctx, opts, certAlias);

        auto prov = certCtxResult.cryptoCtx;
        auto cert = certCtxResult.certCtx;

        return getCertInfo(*cert, hasPin(prov));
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

Q_DECLARE_METATYPE(Crypto::CryptoPro::Impl::GetCertCtxResult)
