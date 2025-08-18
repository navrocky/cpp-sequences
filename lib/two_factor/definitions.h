#pragma once

#include <lib/core/pointers.h>

namespace TwoFactor {

DEFINE_CLASS_POINTER(Service)

/// Режим работы двухфакторного подтверждения
enum class UsageMode {
    /// По умолчанию (используется глобальная настройка)
    DEFAULT,
    /// Включено (принудительно использовать)
    ENABLED,
    /// Выключено (принудительно запретить)
    DISABLED,
};

}
