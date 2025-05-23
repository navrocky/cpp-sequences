#include "config.h"

using namespace Core;

namespace Crypto {
namespace OpenSSL {
namespace Impl {

Config::Config(const ::Config::ConfigNode& config) { keysDir = config["keysDir"].getRequired<QString>(); }

}
}
}
