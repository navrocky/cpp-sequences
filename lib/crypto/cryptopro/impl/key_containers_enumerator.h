#pragma once

#include <vector>

#include <QString>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Перечислитель имен ключевых контейнеров
class KeyContainersEnumerator {
public:
    struct EnumNamesOpts {
        /// Перечислять программные ключи
        bool enumSoftwareKeys = true;
        /// Перечислять аппаратные ключи
        bool enumHardwareKeys = true;
    };

    /// Перечисление имен ключевых контейнеров
    static std::vector<QString> enumNames(const EnumNamesOpts& opts);
};

}
}
}
