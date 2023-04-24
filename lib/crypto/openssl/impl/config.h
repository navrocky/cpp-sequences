#pragma once

#include <memory>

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
using ConfigPtr = std::shared_ptr<const Config>;

}
}
}
