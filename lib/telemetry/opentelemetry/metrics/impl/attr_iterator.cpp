#include "attr_iterator.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

namespace {
Q_LOGGING_CATEGORY(log, "AttrsIterator")
}

AttrIterator::AttrIterator(const Telemetry::Metrics::Attrs& attrs)
    : attrs(attrs)
{
}

bool AttrIterator::ForEachKeyValue(
    opentelemetry::nostd::function_ref<bool(opentelemetry::nostd::string_view, opentelemetry::common::AttributeValue)>
        callback) const noexcept
{
    for (const auto& p : attrs) {

        auto key = p.first.toStdString();
        auto v = p.second;

        std::string strValue;
        opentelemetry::common::AttributeValue attrValue;

        switch (v.type()) {
            case QVariant::String:
                strValue = v.toString().toStdString();
                attrValue = opentelemetry::common::AttributeValue(strValue);
                break;
            case QVariant::Int:
                attrValue = opentelemetry::common::AttributeValue(v.toInt());
                break;
            default:
                qCCritical(log) << "<33393e8f> Unsupported attribute value type:" << v.type();
                return false;
        }
        if (!callback(key, attrValue))
            return false;
    }
    return true;
}

size_t AttrIterator::size() const noexcept { return attrs.size(); }

}
}
}
