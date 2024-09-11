#pragma once

#include <memory>

namespace DB {
namespace Redis {

class Connection;
using ConnectionPtr = std::shared_ptr<Connection>;

class Executor;
using ExecutorPtr = std::shared_ptr<Executor>;

class Command;
using CommandPtr = std::shared_ptr<Command>;

namespace Impl {
class Context;
using ContextPtr = std::shared_ptr<Context>;
}
}
}
