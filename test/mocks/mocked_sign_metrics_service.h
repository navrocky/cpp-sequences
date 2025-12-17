#pragma once

#include <lib/app/services/sign_metrics_service.h>

class MockedSignMetricsService : public App::Services::SignMetricsService {
public:
    void recordSignError(const ContextPtr& ctx, const QString& aliasOrNameOrId) override;
};
