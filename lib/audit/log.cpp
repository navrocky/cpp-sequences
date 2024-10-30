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
    Action action = {
        .id = opts.idGenerator->generate(),
        .createdAt = QDateTime::currentDateTime(),
        .name = descr.name,
        .userId = ctx->userInfo->id,
        .userLogin = ctx->userInfo->login,
        .userEmail = ctx->userInfo->email,
        .data = data,
    };
    for (const auto& b : opts.backends) {
        b->logAction(ctx, action);
    }
}

LogBackend::~LogBackend() { }

}
