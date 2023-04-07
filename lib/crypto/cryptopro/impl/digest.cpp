#include "digest.h"

#include <cpcsp/WinCryptEx.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

Data calcDigestImpl(DWORD provType, ALG_ID algId, const Data& data)
{
    HCRYPTPROV hProv;
    HCRYPTHASH hHash;

    if (!CryptAcquireContext(&hProv, nullptr, nullptr, provType, CRYPT_VERIFYCONTEXT))
        throw CPCSPException(Core::StdError::InternalError, "<dec4d9ea> CryptAcquireContext failed");
    finalize { CryptReleaseContext(hProv, 0); };

    if (!CryptCreateHash(hProv, algId, 0, 0, &hHash))
        throw CPCSPException(Core::StdError::InternalError, "<5d934602> CryptCreateHash failed");
    finalize { CryptDestroyHash(hHash); };

    if (!CryptHashData(hHash, (const BYTE*)(data.data()), data.size(), 0))
        throw CPCSPException(Core::StdError::InternalError, "<198a99d1> CryptHashData failed");

    size_t digestSize;
    DWORD dataLen = sizeof(digestSize);

    if (!CryptGetHashParam(hHash, HP_HASHSIZE, (BYTE*)(&digestSize), &dataLen, 0))
        throw CPCSPException(Core::StdError::InternalError, "<f799421c> CryptGetHashParam failed");

    Data digest(digestSize, 0);
    dataLen = digestSize;
    if (!CryptGetHashParam(hHash, HP_HASHVAL, (BYTE*)(digest.data()), &dataLen, 0))
        throw CPCSPException(Core::StdError::InternalError, "<4e672403> CryptGetHashParam failed");
    return digest;
}

}

Data Digest::calc(Crypto::Digest::Algorithm algorithm, const Data& data) const
{
    switch (algorithm) {
        case Crypto::Digest::Algorithm::GOST_3411_2012_256:
            return calcDigestImpl(PROV_GOST_2012_256, CALG_GR3411_2012_256, data);
        case Crypto::Digest::Algorithm::GOST_3411_2012_512:
            return calcDigestImpl(PROV_GOST_2012_512, CALG_GR3411_2012_512, data);
        default:
            throw Core::Exception(Core::StdError::IllegalArgument, "<08b8bf9b> Unsupported algorithm");
    }
}

}
}
}
