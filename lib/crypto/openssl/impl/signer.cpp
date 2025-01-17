#include "signer.h"

#include <openssl/conf.h>
#include <openssl/err.h>
#include <openssl/evp.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include <openssl/pem.h>

#include "openssl_exception.h"
#include "private_key.h"
#include "tools.h"
#include "x509_cert_repository.h"
#include "x509_certificate.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

namespace {

static const char* SIGN_ALG_SHA256_WITH_RSA_ENCRYPTION = "1.2.840.113549.1.1.11";
static const char* SIGN_ALG_GOST_R3411_12_256_R3410 = "1.2.643.7.1.1.3.2";
static const char* SIGN_ALG_GOST_R3411_12_512_R3410 = "1.2.643.7.1.1.3.3";

const char* getHashAlgForSignAlg(const QString& alg)
{
    if (alg == SIGN_ALG_SHA256_WITH_RSA_ENCRYPTION)
        return "SHA256";
    if (alg == SIGN_ALG_GOST_R3411_12_256_R3410)
        return "GOST R 34.11-2012 with 256 bit hash";
    if (alg == SIGN_ALG_GOST_R3411_12_512_R3410)
        return "GOST R 34.11-2012 with 512 bit hash";
    throw Core::Exception(
        Core::StdError::IllegalArgument, QString("<5f2cf842> Unsupported signature algorithm: %1").arg(alg));
}

const EVP_MD* getDigestByName(const char* algName)
{
    auto alg = EVP_get_digestbyname(algName);
    if (!alg)
        throw OpenSSLException(QString("<7a58911f> Cannot get digest by name: %1, valid names: %2")
                                   .arg(algName, validOpenSSLNames(OBJ_NAME_TYPE_MD_METH).join(", ")));
    return alg;
}

}

Signer::Signer(const Opts& opts)
    : opts(opts)
{
}

Data Signer::sign(const ContextPtr& ctx, const Data& data, const QString& certAlias, const SignOpts& signOpts) const
{
    auto cert = opts.certKeyRepo->getCertByName(ctx, certAlias);
    auto pkey = opts.certKeyRepo->getKeyByName(ctx, certAlias);

    // проверяем валидность сертификата
    checkCertificateValidityPeriod(cert);

    auto evpCtx = EVP_MD_CTX_new();
    if (!evpCtx)
        throw OpenSSLException("<79224170> Context create failed");
    finalize { EVP_MD_CTX_free(evpCtx); };

    auto alg = getDigestByName(getHashAlgForSignAlg(cert->getSignAlgOid()));

    check(EVP_DigestSignInit(evpCtx, nullptr, alg, nullptr, pkey->getKey()), "<4ae5ac2b> EVP_DigestSignInit");

    check(EVP_DigestSignUpdate(evpCtx, data.data(), data.size()), "<5b946d5e> EVP_DigestSignUpdate");

    size_t signSize;
    check(EVP_DigestSignFinal(evpCtx, NULL, &signSize), "<4192eaee> EVP_DigestSignFinal");

    Data result(signSize, 0);
    check(EVP_DigestSignFinal(evpCtx, (unsigned char*)result.data(), &signSize), "<07da3536> EVP_DigestSignFinal");

    return result;
}

Data Signer::signHash(
    const ContextPtr& ctx, const Data& hashData, const QString& certAlias, const SignHashOpts& signHashOpts) const
{
    throw Core::TODOException("<d90325f9>");
}

bool verifyImpl(const Data& data, const Data& signature, const X509CertificatePtr& cert)
{
    // проверяем валидность сертификата
    checkCertificateValidityPeriod(cert);

    auto pubKey = cert->getPublicKey();

    auto ctx = EVP_MD_CTX_new();
    if (!ctx)
        throw OpenSSLException("<1137fd84> Context create failed");
    finalize { EVP_MD_CTX_free(ctx); };

    auto alg = getDigestByName(getHashAlgForSignAlg(cert->getSignAlgOid()));

    check(EVP_DigestVerifyInit(ctx, nullptr, alg, nullptr, pubKey->getKey()), "<fcaa111d> EVP_DigestVerifyInit");
    check(EVP_DigestVerifyUpdate(ctx, data.data(), data.size()), "<b277c653> EVP_DigestVerifyUpdate");

    if (EVP_DigestVerifyFinal(ctx, (const unsigned char*)signature.data(), signature.size()) != 1) {
        const auto errSignatureMismatch = 0x8006e07f;
        auto error = ERR_get_error();
        if (error != errSignatureMismatch)
            throw OpenSSLException(error, "<a67cf45f> Verification failed");
        return false;
    }

    return true;
}

bool Signer::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias,
    const VerifyOpts& verifyOpts) const
{
    auto cert = opts.certKeyRepo->getCertByName(ctx, certAlias);
    return verifyImpl(data, signature, cert);
}

bool Signer::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const Data& cert,
    const VerifyOpts& verifyOpts) const
{
    return verifyImpl(data, signature, X509Certificate::readDER(cert));
}

bool Signer::verifyHash(const ContextPtr& ctx2, const Data& hash, const Data& signature, const QString& certAlias,
    const VerifyOpts& opts) const
{
    throw Core::TODOException("<cdb1b834>");
}

}
}
}
