#pragma once

#include <functional>
#include <hiredis/hiredis.h>

namespace DB {
namespace Redis {
namespace Impl {

class Context {
public:
    Context(redisContext* ctx);
    ~Context();
    redisContext* ctx;
    std::function<void()> reconnect;
};

}
}
}
