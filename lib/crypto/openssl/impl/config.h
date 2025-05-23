#pragma once

#include <QString>
#include <QStringList>

#include <lib/config/config_node.h>

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class Config {
public:
    Config(const ::Config::ConfigNode& config);

    QString keysDir;
};

}
}
}
