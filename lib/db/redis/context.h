#pragma once

#include <hiredis/hiredis.h>

namespace DB {
namespace Redis {
namespace Impl {

class Context {
public:
    Context(redisContext* ctx);
    ~Context();
    redisContext* ctx;
};

}
}
}
