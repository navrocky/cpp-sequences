#pragma once

#include <lib/two_factor/service.h>

class MockedTwoFactorService : public TwoFactor::Service {
public:
    MockedTwoFactorService();
protected:
    bool verificationRequest(const ContextPtr& ctx, const RequestInfo& info) override;
};
