#pragma once

#include <vector>

#include <QString>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class KeyContainersEnumerator {
public:
    KeyContainersEnumerator();

    struct EnumContainerOpts {
        bool enumSoftwareKeys = true;
        bool enumHardwareKeys = true;
    };

    std::vector<QString> enumContainerNames(const EnumContainerOpts& opts) const;
};

}
}
}
