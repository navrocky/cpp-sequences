#pragma once

#include <QString>
#include <QStringList>

#include <lib/core/config.h>

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class Config {
public:
    Config(const Core::ConfigNode& config);

    QString keysDir;
};

}
}
}
