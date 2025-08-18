#include "two_factor.h"

#include <lib/core/sync_http_client.h>
#include <lib/two_factor/kontur/client.h>
#include <lib/two_factor/kontur/service.h>

namespace Configuration {

using namespace Core;

TwoFactor::TwoFactor(const Opts& opts)
{
    auto twoFactorConfig = opts.config["twoFactor"];
    auto konturConfig = twoFactorConfig["kontur"];
    if (konturConfig["enabled"].getOrDefault(false))
        service = buildKonturService(opts, konturConfig).as_nullable();
}

::TwoFactor::ServiceNNPtr TwoFactor::buildKonturService(const Opts& opts, const Config::ConfigNode& config)
{
    using namespace ::TwoFactor::Kontur;
    auto httpClient = makeNNShared<SyncHttpClient>(SyncHttpClient::Opts {
        .logRequests = config["logRequests"].getOrDefault(false),
        .logResponses = config["logResponses"].getOrDefault(false),
    });

    auto client = makeNNShared<Client>(Client::Opts {
        .baseUrl = QUrl(config["baseUrl"].getRequired<QString>()),
        .apiKey = config["apiKey"].getRequired<QString>(),
        .httpClient = httpClient,
    });

    return makeNNShared<Service>(Service::Opts {
        .domain = config["domain"].getRequired<QString>(),
        .checkStatusDelayMsec = config["checkStatusDelayMsec"].getOrDefault(1'000),
        .checkTimeoutMsec = config["checkTimeoutMsec"].getOrDefault(60'000),
        .verificationEnabledByDefault = config["verificationEnabledByDefault"].getOrDefault(true),
        .client = client,
        .dbConnection = opts.dbConnection,
        .userMappingRepo = opts.konturUserMappingRepository,
        .auditLog = opts.auditLog,
    });
}
}
