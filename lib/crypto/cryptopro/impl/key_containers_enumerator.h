#pragma once

#include <set>
#include <vector>

#include <QString>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Перечислитель имен ключевых контейнеров
class KeyContainersEnumerator {
public:
    enum class KeyType {
        HDImage,
        Cloud,
        Hardware,
    };

    /// Перечисление имен ключевых контейнеров
    static std::vector<QString>
    enumNames(const std::set<KeyType>& keyTypes);
};

}
}
}
