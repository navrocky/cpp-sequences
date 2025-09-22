#include "license_metrics_service.h"

#include <QProcess>
#include <QRegularExpression>
#include <QTimer>

#include <lib/core/class_logger.h>
#include <lib/core/exception.h>
#include <lib/core/logger.h>
#include <lib/telemetry/core/metrics/gauge.h>
#include <lib/telemetry/core/metrics/provider.h>

CLASS_LOGGER(Crypto::CryptoPro::Impl::LicenseMetricsService)

namespace Crypto {
namespace CryptoPro {
namespace Impl {

LicenseMetricsService::LicenseMetricsService(Opts&& opts)
    : opts(std::move(opts))
    , cpLicenseIsValidGauge(Telemetry::Metrics::Provider::instance()->createIntGauge(
          "cp_license_is_valid", "CP license: is valid (1 - valid, 0 - invalid/expired)"))
    , cpLicenseDaysToExpireGauge(Telemetry::Metrics::Provider::instance()->createIntGauge(
          "cp_license_days_to_expire", "CP license: days to expire"))
{
    Core::logInit(log, "<7ea8491a>",
        {
            LOG_VAR(opts.checkIntervalSecs),
        });

    if (opts.checkIntervalSecs == 0)
        return;

    auto timer = new QTimer(this);
    QTimer::singleShot(0, this, &LicenseMetricsService::check);
    timer->setInterval(opts.checkIntervalSecs * 1000);
    timer->start();
    connect(timer, &QTimer::timeout, this, &LicenseMetricsService::check);
}

void LicenseMetricsService::check()
{
    if (process)
        return;

    QString command = "/opt/cprocsp/sbin/amd64/cpconfig";
    QStringList args;
    args << "-license";
    args << "-view";
    qDebug(log).noquote().nospace() << "<224f40a2> Check CryptoPro license: " << command << args;

    process = new QProcess(this);
    connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
        &LicenseMetricsService::processFinished);
    connect(process, qOverload<QProcess::ProcessError>(&QProcess::errorOccurred), this,
        [](QProcess::ProcessError error) { qCritical(log) << "<2342c6b7> Cannot execute process: " << error; });
    process->start(command, args, QProcess::ReadOnly);
}

void LicenseMetricsService::processFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    process->deleteLater();
    if (exitCode != 0 &&
        // При невалидной лицензии возвращается код 3, это стандартная ситуация
        exitCode != 3) {
        // ошибка
        auto stdout = process->readAllStandardOutput();
        auto stderr = process->readAllStandardError();
        qCritical(log).noquote().nospace() << "<792f8229> Cannot get CryptoPro license: exitCode=" << exitCode
                                           << ", stdout=(" << stdout << "), stderr=(" << stderr << ")";
        return;
    }

    auto output = process->readAllStandardOutput();
    License license;
    try {
        license = parseLicense(output);
    } catch (const std::exception& e) {
        qCritical(log).noquote().nospace() << "<0ecf58d7> Parse license error: " << Core::exceptionToString(e);
        return;
    }

    cpLicenseIsValidGauge->record(license.valid ? 1 : 0);
    if (license.expiresInDays)
        cpLicenseDaysToExpireGauge->record(license.expiresInDays.value());

    qDebug(log).noquote().nospace() << "<15d39a97> License type=" << license.type << ", expires="
                                    << (license.expiresInDays ? QString("%1 days").arg(license.expiresInDays.value())
                                                              : "never")
                                    << ", valid=" << license.valid;
}

Q_GLOBAL_STATIC_WITH_ARGS(
    QRegularExpression, serialRx, ("License validity:\n([0-9A-Z]+)", QRegularExpression::MultilineOption))
Q_GLOBAL_STATIC_WITH_ARGS(
    QRegularExpression, expiresRx, ("Expires: ([0-9]+) (day)?", QRegularExpression::MultilineOption))
Q_GLOBAL_STATIC_WITH_ARGS(
    QRegularExpression, typeRx, ("License type: ([^.]+)\\.?\n?", QRegularExpression::MultilineOption))
Q_GLOBAL_STATIC_WITH_ARGS(
    QRegularExpression, expiredRx, ("License is expired or not yet valid", QRegularExpression::MultilineOption))

License LicenseMetricsService::parseLicense(const QString& s)
{
    License res;
    auto serialMatch = serialRx->match(s);
    if (!serialMatch.hasMatch())
        throw Core::InternalErrorException("<a6d8f354> No license found");
    res.serial = serialMatch.captured(1);

    auto expiresMatch = expiresRx->match(s);
    if (expiresMatch.hasMatch()) {
        if (expiresMatch.captured(2) != "day")
            throw Core::InternalErrorException("<c33d2ce4> Unsupported expires unit");
        res.expiresInDays = expiresMatch.captured(1).toInt();
    }

    auto typeMatch = typeRx->match(s);
    if (typeMatch.hasMatch())
        res.type = typeMatch.captured(1).trimmed();

    auto expiredMatch = expiredRx->match(s);
    res.valid = !expiredMatch.hasMatch();

    return res;
}

}
}
}
