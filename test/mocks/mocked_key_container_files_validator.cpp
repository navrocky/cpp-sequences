#include "mocked_key_container_files_validator.h"

void MockedKeyContainersCryptoProvider::validate(
    const ContextPtr& ctx, const Id& id, KeyContainers::NewKeyContainer& keyContainer)
{
}

void MockedKeyContainersCryptoProvider::remove(const ContextPtr& ctx, const KeyContainers::KeyContainer& keyContainer)
{
}

void MockedKeyContainersCryptoProvider::validatePin(const ContextPtr& ctx, const Id& id, const QString& pin) { }
