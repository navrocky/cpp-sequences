#include "log.h"

#include <lib/core/context.h>
#include <lib/core/id_generator.h>

#include "common_attrs.h"

namespace Audit {

Log::Log(Opts&& opts)
    : opts(std::move(opts))
{
}

void mergeMap(QVariantMap& dst, const QVariantMap& src)
{
    const auto& keys = src.keys();
    for (const auto& key : keys) {
        auto v = src[key];
        bool skip = v.isNull() || !v.isValid();

        // skip empty strings
        if (v.type() == QVariant::String && v.toString().isEmpty())
            skip = true;

        if (!skip)
            dst[key] = v;
    }
}

void Log::logAction(const ContextPtr& ctx, const ActionDescriptor& descr, const QVariantMap& data)
{
    if (ctx->skipAuditLog)
        return;
    QVariantMap m;
    mergeMap(m, data);
    m[CommonAttrs::REQUEST_ID_ATTR.name] = ctx->requestId.getId();

    auto ctxAttrs = getAttrsFromContext(ctx);
    if (!ctxAttrs.empty())
        mergeMap(m, ctxAttrs);

    Action action = {
        .id = opts.idGenerator->generate(),
        .createdAt = QDateTime::currentDateTime(),
        .name = descr.name,
        .data = m,
    };

    if (ctx->userInfo) {
        action.userId = ctx->userInfo->id;
        action.userLogin = ctx->userInfo->login;
        action.userEmail = ctx->userInfo->email;
    }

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
    const auto& keys = data.keys();
    for (const auto& key : keys) {
        m[key] = data[key];
    }
    ctx->state[CONTEXT_ATTRS_KEY] = m;
}
}
