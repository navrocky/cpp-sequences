#pragma once

#include <QString>

#include <cpcsp/CSP_WinCrypt.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/core/required_ptr.h>
#include <lib/core/thread_cache.h>
#include <lib/core/wrapper.h>

#include "../../definitions.h"
#include "../../key_containers.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

// By now provType seems to be ignored by CryptoPro, so for example we can open a container with GOST_2012_256 keys
// by PROV_RSA_AES provider
static const auto DefaultProvType = PROV_GOST_2012_256;
static const auto Encoding = PKCS_7_ASN_ENCODING | X509_ASN_ENCODING;

class CPCSPException : public Core::Exception {
public:
    CPCSPException(const QString& type, const QString& msg);
    CPCSPException(const QString& msg);
};

struct ProviderInfo {
    HCRYPTPROV hProv = 0;
    DWORD keySpec = AT_KEYEXCHANGE;
    Id certId;
    QString certName;
};

Wrapper<ProviderInfo> createProvider(QString pin, QString keyName, QString keyStore, bool removable, Id certId, const QString& certName, const RemovableKeyContainersPtr& removableKeyContainers);
Wrapper<PCCERT_CONTEXT> loadCertFromStore(const ConfigPtr& config, const QString& certAlias);

Wrapper<PCCERT_CONTEXT> getCertCtxFromProv(const ContextPtr& ctx, HCRYPTPROV hProv, DWORD keySpec);

QString getContainerFullName(const QString& group, const QString& name);

class CryptoContextProvider : public QObject {
    Q_OBJECT
public:
    using ProviderInfoWrapper = Wrapper<ProviderInfo>;

    struct Opts {
        ConfigPtr config;
        KeyContainerProviderNNPtr keyContainerProvider;
        KeyContainersFileStoreNNPtr store;
        RemovableKeyContainersPtr removableKeyContainers;
    };

    CryptoContextProvider(const Opts& opts);

    ProviderInfoWrapper createByName(const ContextPtr& ctx, const QString& certAlias);
    ProviderInfoWrapper createEmpty();


    void resetCachedContext(const QString& certAlias);

private:
    void removableKClistChanged(std::vector<Crypto::RemovableKeyContainer> added, std::vector<RemovableKeyContainer> removed);
    ProviderInfoWrapper createByNameImpl(const ContextPtr& ctx, const QString& certAlias);
    bool isUseCache();

    Opts opts;
    Core::ThreadCache<QString, ProviderInfoWrapper> providerInfoCache;
};

template <typename Block, typename Result = typename std::invoke_result<Block>::type>
Result handleCSPErrorAndResetCache(
    const CryptoContextProviderPtr& cryptoContextProvider, const QString& certAlias, Block&& block)
{
    try {
        return block();
    } catch (const CPCSPException& e) {
        cryptoContextProvider->resetCachedContext(certAlias);
        throw e;
    }
}

Data getCryptFuncResultData(
    const std::function<bool(BYTE* pbData, DWORD* pdwDataLen)>& func, const QString& errorMessage);

template <typename T>
T getCryptFuncNumericResult(
    const std::function<bool(BYTE* pbData, DWORD* pdwDataLen)>& func, const QString& errorMessage)
{
    DWORD dataLen = 0;
    if (!func(nullptr, &dataLen))
        throw CPCSPException(errorMessage);
    if (sizeof(T) != dataLen)
        throw Core::InternalErrorException(QString("<ab05a0f0> Wrong data size: %1").arg(errorMessage));
    T res = 0;
    if (!func((BYTE*)&res, &dataLen))
        throw CPCSPException(errorMessage);
    return res;
}

}
}
}
