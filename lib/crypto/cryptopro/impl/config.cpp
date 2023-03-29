#include "config.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

using namespace Core;

Config::Config(const Core::Config& config)
{
    keyStore = requireString(config, "keystore");
    for (const auto& it : config["keys"].toList()) {
        keys.push_back(Key(it.toMap()));
    }
}

const Key* Config::getKey(const QString& name) const
{
    for (const auto& it : keys) {
        if (it.name == name)
            return &it;
    }
    return nullptr;
}

Key::Key(const Core::Config& config)
{
    name = requireString(config, "name");
    alias = optionalString(config, "alias");
    pin = optionalString(config, "pin");
}

}
}
}
