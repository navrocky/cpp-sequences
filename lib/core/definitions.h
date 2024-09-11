#pragma once

#include <memory>

struct Context;
using ContextPtr = std::shared_ptr<Context>;

namespace Core {

class CommandLineOptions;
using CommandLineOptionsPtr = std::shared_ptr<CommandLineOptions>;

}
