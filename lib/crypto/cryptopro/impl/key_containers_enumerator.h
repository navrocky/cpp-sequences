#pragma once

#include <vector>

#include <QString>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Перечислитель имен ключевых контейнеров
class KeyContainersEnumerator {
public:
    /// Перечисление имен ключевых контейнеров
    static std::vector<QString> enumNames(bool enumHardwareKeys);
};

}
}
}
