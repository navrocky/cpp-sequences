#include "mocked_two_factor_service.h"

MockedTwoFactorService::MockedTwoFactorService()
    : TwoFactor::Service(false)
{
}

bool MockedTwoFactorService::verificationRequest(const ContextPtr& ctx, const RequestInfo& info) { return true; }
