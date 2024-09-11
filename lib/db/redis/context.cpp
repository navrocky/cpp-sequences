#include "context.h"

namespace DB {
namespace Redis {
namespace Impl {

Context::Context(redisContext* ctx)
    : ctx(ctx)
{
}

Context::~Context() { redisFree(ctx); }

}
}
}
