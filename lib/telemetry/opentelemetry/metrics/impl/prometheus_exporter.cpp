#include "prometheus_exporter.h"

#include <opentelemetry/exporters/prometheus/exporter_utils.h>
#include <prometheus/text_serializer.h>

#include <QLoggingCategory>

namespace {
Q_LOGGING_CATEGORY(logger, "PrometheusExporterImpl")
}

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

PrometheusExporter::PrometheusExporter() { }

QString PrometheusExporter::getMetricsAsText()
{
    auto metrics = collect();
    prometheus::TextSerializer serializer;
    return QString::fromStdString(serializer.Serialize(metrics));
}

opentelemetry::sdk::metrics::AggregationTemporality PrometheusExporter::GetAggregationTemporality(
    opentelemetry::sdk::metrics::InstrumentType instrument_type) const noexcept
{
    return opentelemetry::sdk::metrics::AggregationTemporality::kCumulative;
}

bool PrometheusExporter::OnForceFlush(std::chrono::microseconds timeout) noexcept { return true; }

bool PrometheusExporter::OnShutDown(std::chrono::microseconds timeout) noexcept { return true; }

std::vector<prometheus::MetricFamily> PrometheusExporter::collect()
{
    if (IsShutdown()) {
        qCWarning(logger) << "<7b5fd7a6> Exporter is shutdown, can not invoke collect operation";
        return {};
    }
    std::lock_guard<std::mutex> lock(collectionLock);
    std::vector<prometheus::MetricFamily> result;
    Collect([&result](opentelemetry::sdk::metrics::ResourceMetrics& metric_data) {
        auto prometheus_metric_data
            = opentelemetry::exporter::metrics::PrometheusExporterUtils::TranslateToPrometheus(metric_data);
        for (auto& data : prometheus_metric_data)
            result.emplace_back(data);
        return true;
    });
    return result;
}

}
}
}
