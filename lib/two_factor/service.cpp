#include "service.h"

#include <lib/core/exception.h>

namespace TwoFactor {

Service::~Service() { }

void Service::verificationRequestAndThrow(const ContextPtr& ctx, const RequestInfo& info)
{
    if (!verificationRequest(ctx, info))
        throw Core::ForbiddenException(QString("<d5d497d3> Operation rejected by user: %1").arg(info.operation));
}

}
