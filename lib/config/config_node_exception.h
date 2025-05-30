#pragma once

#include <lib/core/exception.h>

#include "path.h"

namespace Config {

class ConfigNodeException : public Core::Exception {
public:
    ConfigNodeException(const QString& type, const QString& message, const Path& path);
};

}
