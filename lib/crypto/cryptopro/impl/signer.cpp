#include "signer.h"

#include <stdexcept>
#include <vector>

#include <cpcsp/CSP_WinDef.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/core/finalize.h>
#include <lib/core/wrapper.h>

#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

QString getContainerName(const QString& keyStore, const QString& certAlias)
{
    return QString("\\\\.\\%1\\%2").arg(keyStore, certAlias);
}

Wrapper<HCRYPTPROV> createContext(DWORD provType, const ConfigPtr& config, const QString& certAlias)
{
    HCRYPTPROV hProv;
    auto name = getContainerName(config->keyStore, certAlias).toUtf8();

    if (!CryptAcquireContext(&hProv, name.data(), nullptr, provType, 0))
        throw CPCSPException("<84a00695> Cannot acquire context");

    auto wrapped = wrap(hProv, [](const auto& h) { CryptReleaseContext(h, 0); });

    auto key = config->getKey(certAlias);
    if (key) {
        auto pin = key->pin.toUtf8();
        CryptSetProvParam(hProv, PP_SIGNATURE_PIN, (const BYTE*)pin.data(), 0);
    }

    return wrapped;
}

Wrapper<HCRYPTHASH> calcHash(HCRYPTPROV hProv, ALG_ID algId, const Data& data)
{
    HCRYPTHASH hHash;
    if (!CryptCreateHash(hProv, algId, 0, 0, &hHash))
        throw CPCSPException("<9763137a> Error during CryptCreateHash");

    auto wrapped = wrap(hHash, [](const auto& h) { CryptDestroyHash(h); });

    if (!CryptHashData(hHash, (const BYTE*)(data.data()), data.size(), 0))
        throw CPCSPException("<d14294e9> Error during CryptHashData");

    return wrapped;
}

}

Signer::Signer(const ConfigPtr& config)
    : config(config)
{
}

Data Signer::sign(const Data& data, const QString& certAlias) const
{
    // TODO detect prov type and alg id from private key
    auto ctx = createContext(PROV_GOST_2012_256, config, certAlias);
    auto hash = calcHash(ctx.getValue(), CALG_GR3411_2012_256, data);

    DWORD dwSigLen = 0;
    if (!CryptSignHash(hash.getValue(), AT_SIGNATURE, nullptr, 0, nullptr, &dwSigLen))
        throw CPCSPException("<b0ec6c5b> Error during CryptSignHash");

    Data signature(dwSigLen, 0);

    if (!CryptSignHash(hash.getValue(), AT_SIGNATURE, nullptr, 0, (BYTE*)signature.data(), &dwSigLen))
        throw CPCSPException("<212ea350> Error during CryptSignHash");

    return signature;
}

bool Signer::verify(const Data& data, const Data& signature, const QString& certAlias) const
{
    // TODO detect prov type and alg id from private key
    auto ctx = createContext(PROV_GOST_2012_256, config, certAlias);
    auto hash = calcHash(ctx.getValue(), CALG_GR3411_2012_256, data);

    HCRYPTKEY hPubKey;
    if (!CryptGetUserKey(ctx.getValue(), AT_SIGNATURE, &hPubKey))
        throw CPCSPException("<0eb19c9e> Cannot get public key");
    finalize { CryptDestroyKey(hPubKey); };

    if (!CryptVerifySignature(hash.getValue(), (const BYTE*)signature.data(), signature.size(), hPubKey, nullptr, 0)) {
        if (GetLastError() == (DWORD)NTE_BAD_SIGNATURE)
            return false;
        throw CPCSPException("<a3880c27> Cannot verify signature");
    }
    return true;
}

}
}
}
