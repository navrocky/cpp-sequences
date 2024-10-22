#pragma once

#include "../../key_containers.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class KeyContainers : public Crypto::KeyContainers {
public:
    void validate(const ContextPtr& ctx, KeyContainer& keyContainer) const override;
    void remove(const ContextPtr& ctx, const KeyContainer& keyContainer) const override;
    std::vector<QString> getRemovableFQCNs() override;
    void validatePin(const ContextPtr& ctx, const QString& name, const QString& pin) const override;
};
}
}
}
