#include "cert_info_fetcher.h"

#include <QTimeZone>

#include <lib/core/finalize.h>

#include "mutex.h"
#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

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

CertInfoFetcher::Info CertInfoFetcher::get(const ContextPtr& ctx, const QString& certAlias) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.m->getLock();
        auto cert = getCertCtx(ctx, certAlias);
        auto ci = (*cert)->pCertInfo;
        Info info;
        info.signatureAlgOid = ci->SignatureAlgorithm.pszObjId;
        info.subject = getName(*cert, 0);
        info.issuer = getName(*cert, CERT_NAME_ISSUER_FLAG);
        auto serial = blobToBytes(ci->SerialNumber);
        std::reverse(serial.begin(), serial.end());
        info.serial = serial;
        info.notBefore = fileTimeToDateTime(ci->NotBefore);
        info.notAfter = fileTimeToDateTime(ci->NotAfter);
        info.body = QByteArray((const char*)(*cert)->pbCertEncoded, (*cert)->cbCertEncoded);
        return info;
    });
}

Wrapper<PCCERT_CONTEXT> CertInfoFetcher::getCertCtx(const ContextPtr& ctx, const QString& certAlias) const
{
    auto cert = loadCertFromStore(opts.config, certAlias);
    if (cert.isNotEmpty())
        return cert;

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

    return wrap(certCtx, [](PCCERT_CONTEXT ctx) {
        if (!CertFreeCertificateContext(ctx))
            throw CPCSPException("<432e9082>");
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
