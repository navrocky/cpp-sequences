#include "context.h"

#include <QDebug>

Q_DECLARE_METATYPE(CtxCachePtr)

QDebug operator<<(QDebug d, const ContextPtr& ctx) { return d << ctx->requestId; }

ContextPtr createInternalCtx(const ContextPtr& ctx)
{
    auto newCtx = std::make_shared<Context>(*ctx);
    newCtx->internalCall = true;
    return newCtx;
}

CtxCachePtr getCacheFromCtx(const ContextPtr& ctx, const QString& cacheName)
{
    auto& state = ctx->state;
    auto it = state.find(cacheName);
    if (it != state.end())
        return it->second.value<CtxCachePtr>();
    auto cache = makeShared<QVariantMap>();
    state[cacheName] = QVariant::fromValue(cache);
    return cache;
}
