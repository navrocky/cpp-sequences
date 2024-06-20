#pragma once

#include <lib/key_containers/key_containers.h>

class MockedKeyContainerFilesValidator : public KeyContainers::KeyContainerFilesValidator {
public:
    void validate(const ContextPtr& ctx, KeyContainers::NewKeyContainer& keyContainer) override;
};
