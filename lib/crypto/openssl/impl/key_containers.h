#pragma once

#include "../../key_containers.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class KeyContainers : public Crypto::KeyContainers {
public:
    void validateFiles(const ContextPtr& ctx, KeyContainerFiles& files) const override;
};
}
}
}
