#pragma once

#include <lib/audit/log.h>

class MockedAuditLogBackend : public Audit::LogBackend
{
public:
    void logAction(const ContextPtr& ctx, const Audit::Action& action) override;
};
