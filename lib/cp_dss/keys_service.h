#pragma once

#include <lib/audit/definitions.h>
#include <lib/core/context.h>
#include <lib/core/promise.h>
#include <lib/crypto/definitions.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>
#include <lib/two_factor/definitions.h>

#include "definitions.h"
#include "model.h"

namespace CpDss {

class KeysService {
public:
    struct Opts {
        Crypto::ProviderNNPtr cryptoProvider;
        CertMetaRepositoryNNPtr certMetaRepo;
        DB::ConnectionNNPtr dbConnection;
        TwoFactor::ServicePtr twoFactorService;
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        Audit::LogNNPtr auditLog;
    };

    KeysService(Opts&& opts);

    Promise<QByteArray> getAgreeKey(const ContextPtr& ctx, const IntID& certificateId, const QByteArray& mask,
        const QByteArray& publicKeyInfo, const QByteArray& ukm);

private:
    Opts opts;
};

}
