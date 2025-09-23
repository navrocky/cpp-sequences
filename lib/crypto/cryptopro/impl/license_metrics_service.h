#pragma once

#include <optional>

#include <QObject>
#include <QPointer>
#include <QProcess>

#include <lib/telemetry/core/metrics/definitions.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

struct License {
    QString serial;
    QString type;
    std::optional<int> expiresInDays;
    bool valid;
};

/**
 * Публикует метрику с лицензией КриптоПро
 */
class LicenseMetricsService : public QObject {
    Q_OBJECT
public:
    struct Opts {
        /// Интервал проверки в секундах (0 - выключено)
        int checkIntervalSecs = 0;
        Telemetry::Metrics::ProviderNNPtr metricsProvider;
    };
    LicenseMetricsService(Opts&& opts);

    static License parseLicense(const QString& s);

private slots:
    void check();
    void processFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    Opts opts;
    QPointer<QProcess> process;
    Telemetry::Metrics::GaugePtr<int64_t> cpLicenseIsValidGauge;
    Telemetry::Metrics::GaugePtr<int64_t> cpLicenseDaysToExpireGauge;
};

}
}
}
