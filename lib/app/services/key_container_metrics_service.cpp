#include "key_container_metrics_service.h"

#include <QTimer>
#include <QtConcurrentRun>

#include <lib/core/class_logger.h>
#include <lib/core/logger.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/key_containers.h>
#include <lib/crypto/provider.h>
#include <lib/key_containers/key_containers.h>
#include <lib/telemetry/core/metrics/definitions.h>
#include <lib/telemetry/core/metrics/gauge.h>
#include <lib/telemetry/core/metrics/provider.h>

CLASS_LOGGER(App::Services::ConfigurationServiceImpl)

namespace App {
namespace Services {

struct KeyContainerMetricsServiceImpl {
    KeyContainerMetricsService::Opts opts;
    std::shared_ptr<QTimer> timer;
    Telemetry::Metrics::GaugePtr<int64_t> validCertGauge;
};

namespace {
void checkImpl(const std::shared_ptr<KeyContainerMetricsServiceImpl>& d)
{
    auto ctx = std::make_shared<Context>();
    ctx->requestId = Core::RequestId::generate();
    ctx->internalCall = true;

    auto kcs = d->opts.keyContainersService->findAll(ctx);
    auto certInfoFetcher = d->opts.cryptoProvider->getCertInfoFetcher();

    auto kc = d->opts.cryptoProvider->getRemovableKeyContainers();
    auto removableContainers = kc->getList() >> mapToSet([](const auto& kc) { return kc.name; });

    auto now = QDateTime::currentDateTimeUtc();

    for (const auto& kc : kcs) {
        auto isOnline = removableContainers.find(kc.name) != removableContainers.end();
        if (!isOnline)
            continue;

        auto info = certInfoFetcher->get(ctx, kc.id);

        bool valid = now >= info.notBefore && now < info.notAfter;

        auto aliasOrNameOrId = kc.alias;
        if (aliasOrNameOrId.isEmpty())
            aliasOrNameOrId = kc.name;
        if (aliasOrNameOrId.isEmpty())
            aliasOrNameOrId = kc.id;

        d->validCertGauge->record(valid ? 1 : 0,
            {
                { "alias_or_name_or_id", aliasOrNameOrId },
            });
    }
}
}

KeyContainerMetricsService::KeyContainerMetricsService(const Opts& opts)
    : d(new KeyContainerMetricsServiceImpl {
          .opts = opts,
          .validCertGauge = opts.metricsProvider->createIntGauge("valid_certificates",
              "Certificate validity with distribution by attribute 'alias_or_name_or_id' (1 - valid, 0 - invalid)"),
      })
{
    Core::logInit(log, "<e7eedf5c>",
        {
            LOG_VAR(opts.checkIntervalInMsecs),
        });

    if (opts.checkIntervalInMsecs > 0) {
        d->timer = std::make_shared<QTimer>();
        d->timer->setInterval(opts.checkIntervalInMsecs);
        auto dCopy = d;

        auto check = [dCopy]() {
            QtConcurrent::run([dCopy]() {
                try {
                    checkImpl(dCopy);
                } catch (const std::exception& e) {
                    qCCritical(log).noquote() << Core::exceptionToString(e);
                }
            });
        };

        QObject::connect(d->timer.get(), &QTimer::timeout, check);
        d->timer->start();
        QTimer::singleShot(0, check);
    }
}

}
}
