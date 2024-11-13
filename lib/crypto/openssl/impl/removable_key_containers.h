#pragma once

#include "../../key_containers.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class RemovableKeyContainers : public Crypto::RemovableKeyContainers {
public:
    std::vector<RemovableKeyContainer> getList() override;
};
}
}
}
