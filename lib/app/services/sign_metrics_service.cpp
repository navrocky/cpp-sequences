#include "sign_metrics_service.h"

#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/provider.h>

namespace App {
namespace Services {

SignMetricsService::SignMetricsService()
    : signErrorsCounter(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "sign_errors", "Count of sign errors with distribution by attribute 'alias_or_name_or_id'"))
{
}

void SignMetricsService::recordSignError(const ContextPtr& ctx, const QString& aliasOrNameOrId)
{
    signErrorsCounter->inc({ { "alias_or_name_or_id", aliasOrNameOrId } });
}

}
}
