#include "service.h"

#include <lib/core/exception.h>

namespace TwoFactor {

Service::Service(bool enabledByDefault)
    : enabledByDefault(enabledByDefault)
{
}

Service::~Service() { }

void Service::verificationRequestAndThrow(const ContextPtr& ctx, UsageMode mode, const RequestInfo& info)
{
    bool enabled = enabledByDefault;
    switch (mode) {
        case UsageMode::DEFAULT:
            break;
        case UsageMode::ENABLED:
            enabled = true;
            break;
        case UsageMode::DISABLED:
            enabled = false;
            break;
    }
    if (!enabled)
        return;
    if (!verificationRequest(ctx, info))
        throw Core::ForbiddenException(QString("<d5d497d3> Operation rejected by user: %1").arg(info.operation));
}

}
