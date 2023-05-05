#include "config.h"

using namespace Core;

namespace Crypto {
namespace OpenSSL {
namespace Impl {

Config::Config(const Core::ConfigNode& config)
{
    keysDir = config["keysDir"].reqStr();
}

}
}
}
