#include "digest.h"

#include <openssl/evp.h>

#include <lib/core/finalize.h>

#include "openssl_exception.h"
#include "tools.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

Data Digest::calc(const ContextPtr& ctx, Algorithm algorithm, const Data& data) const
{
    auto mdCtx = EVP_MD_CTX_new();
    finalize { EVP_MD_CTX_free(mdCtx); };

    const char* algName;
    switch (algorithm) {
        case Algorithm::GOST_3411_2012_256:
            algName = "GOST R 34.11-2012 with 256 bit hash";
            break;
        case Algorithm::GOST_3411_2012_512:
            algName = "GOST R 34.11-2012 with 512 bit hash";
            break;
        case Algorithm::SHA1:
            algName = "RSA-SHA1";
            break;
    }

    auto alg = EVP_get_digestbyname(algName);
    if (!alg)
        throw OpenSSLException(QString("<7a58911f> Cannot get digest by name: %1, valid names: %2")
                                   .arg(algName, validOpenSSLNames(OBJ_NAME_TYPE_MD_METH).join(", ")));

    if (EVP_DigestInit_ex(mdCtx, alg, nullptr) != 1)
        throw OpenSSLException("<c677f026> Cannot init digest");

    if (EVP_DigestUpdate(mdCtx, data.data(), data.size()) != 1)
        throw OpenSSLException("<3388bd7f> Cannot update digest");

    unsigned char mdValue[EVP_MAX_MD_SIZE];

    unsigned int mdLen;
    if (EVP_DigestFinal_ex(mdCtx, mdValue, &mdLen) != 1)
        throw OpenSSLException("<ab09cdc6> Cannot finalize digest");

    return Data(reinterpret_cast<const char*>(mdValue), mdLen);
}

}
}
}
