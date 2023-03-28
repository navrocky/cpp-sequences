#pragma once

#include <unordered_map>

#include <QString>
#include <QVariant>

namespace Telemetry {
namespace Metrics {

using Attrs = std::unordered_map<QString, QVariant>;

}
}
