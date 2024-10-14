#include "context.h"

#include <QDebug>

QDebug operator<<(QDebug d, const ContextPtr& ctx) { return d << QString("{%1}").arg(ctx->requestId); }

ContextPtr createInternalCtx(const ContextPtr& ctx)
{
    auto newCtx = std::make_shared<Context>(*ctx);
    newCtx->internalCall = true;
    return newCtx;
}
