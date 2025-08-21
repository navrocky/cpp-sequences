#pragma once

#include <QString>

#include <lib/core/definitions.h>
#include <lib/core/types.h>

namespace CpDss {

template <typename Opts>
void checkTwoFactor(const ContextPtr& ctx, const Opts& opts, const QString& operation, const Id& containerId)
{
    if (opts.twoFactorService) {
        auto kc = opts.keyContainersService->findById(ctx, containerId);
        if (kc)
            opts.twoFactorService->verificationRequestAndThrow(ctx, kc->twoFactorMode, { .operation = operation });
    }
}

}
