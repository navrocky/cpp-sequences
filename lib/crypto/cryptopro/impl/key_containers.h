#pragma once

#include <lib/core/required_ptr.h>

#include "../../key_containers.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Специфичные для КриптоПРО операции производимые с хранимыми ключевыми контейнерами
class KeyContainers : public Crypto::KeyContainers {
public:
    struct Opts {
        MutexNNPtr mutex;
        KeyContainersFileStoreNNPtr store;
        CryptoContextProviderNNPtr cryptoContextProvider;
    };

    KeyContainers(const Opts& opts);

    void validate(const ContextPtr& ctx, KeyContainer& keyContainer) const override;
    void validatePin(const ContextPtr& ctx, const QString& name, const QString& pin) const override;
    void remove(const ContextPtr& ctx, const KeyContainer& keyContainer) const override;

private:
    void checkAndFixFileNames(KeyContainerFiles& files) const;
    void validateContainer(const ContextPtr& ctx, const KeyContainer& kc) const;

    Opts opts;
};
}
}
}
