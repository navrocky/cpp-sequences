#pragma once

#include <lib/core/definitions.h>

#include "model.h"

namespace CpDss {

class PolicyService {
public:
    struct Opts {
        // Crypto::ProviderNNPtr cryptoProvider;
        // CertMetaRepositoryNNPtr certMetaRepo;
        // DB::ConnectionNNPtr dbConnection;
    };
    PolicyService(Opts&& opts);

    Policy getPolicy(const ContextPtr& ctx, const QString& requestHost);

private:
    Opts opts;
};

}
