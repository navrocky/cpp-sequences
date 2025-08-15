#pragma once

#include "lib/audit/definitions.h"
#include "lib/db/definitions.h"
#include <lib/config/config_node.h>
#include <lib/two_factor/definitions.h>
#include <lib/two_factor/kontur/definitions.h>

class QNetworkAccessManager;

namespace Configuration {

class TwoFactor {
public:
    struct Opts {
        NotNullPtr<QNetworkAccessManager> networkAccessManager;
        Audit::LogNNPtr auditLog;
        Config::ConfigNode config;
        DB::ConnectionNNPtr dbConnection;
        ::TwoFactor::Kontur::UserMappingRepositoryNNPtr konturUserMappingRepository;
    };

    TwoFactor(const Opts& opts);

    ::TwoFactor::ServicePtr service;

private:
    ::TwoFactor::ServiceNNPtr buildKonturService(const Opts& opts, const Config::ConfigNode& config);
};

}
