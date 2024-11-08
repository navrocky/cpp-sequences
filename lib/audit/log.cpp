#include "log.h"

#include <lib/core/context.h>
#include <lib/core/id_generator.h>

namespace Audit {

Log::Log(Opts&& opts)
    : opts(std::move(opts))
{
}

void Log::logAction(const ContextPtr& ctx, const ActionDescriptor& descr, const QVariantMap& data)
{
    auto m = data;

    auto ctxAttrs = getAttrsFromContext(ctx);
    if (!ctxAttrs.empty()) {
        auto keys = ctxAttrs.keys();
        for (const auto& key : keys) {
            m[key] = ctxAttrs[key];
        }
    }

    Action action = {
        .id = opts.idGenerator->generate(),
        .createdAt = QDateTime::currentDateTime(),
        .name = descr.name,
        .userId = ctx->userInfo->id,
        .userLogin = ctx->userInfo->login,
        .userEmail = ctx->userInfo->email,
        .data = m,
    };
    for (const auto& b : opts.backends) {
        b->logAction(ctx, action);
    }
}

LogBackend::~LogBackend() { }

static const char* CONTEXT_ATTRS_KEY = "audit_attrs";

QVariantMap getAttrsFromContext(const ContextPtr& ctx) { return ctx->state[CONTEXT_ATTRS_KEY].toMap(); }

void addAttrsToContext(const ContextPtr& ctx, const QVariantMap& data)
{
    auto it = ctx->state.find(CONTEXT_ATTRS_KEY);
    QVariantMap m;
    if (it != ctx->state.end()) {
        m = it->second.toMap();
    }
    auto keys = data.keys();
    for (const auto& key : keys) {
        m[key] = data[key];
    }
    ctx->state[CONTEXT_ATTRS_KEY] = m;
}
}
