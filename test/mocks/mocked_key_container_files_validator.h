#pragma once

#include <lib/key_containers/key_containers.h>

class MockedKeyContainersCryptoProvider : public KeyContainers::CryptoProvider {
public:
    void validate(const ContextPtr& ctx, const Id& id, KeyContainers::NewKeyContainer& keyContainer) override;
    void remove(const ContextPtr& ctx, const KeyContainers::KeyContainer& keyContainer) override;
    void validatePin(const ContextPtr& ctx, const Id& id, const QString& pin) override;
};
