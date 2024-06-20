#pragma once

#include "../../key_containers.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class KeyContainers : public Crypto::KeyContainers {
public:
    KeyContainers(const KeyContainersFileStorePtr& store, const ConfigPtr& config);
    void validate(const ContextPtr& ctx, KeyContainer& keyContainer) const override;

private:
    void checkAndFixFileNames(KeyContainerFiles& files) const;
    void validateContainer(const KeyContainerFiles& files) const;

    KeyContainersFileStorePtr store;
    ConfigPtr config;
};
}
}
}
