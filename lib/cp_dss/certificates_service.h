#pragma once

#include <random>

#include <lib/core/context.h>
#include <lib/core/json_tools.h>
#include <lib/core/types.h>
#include <lib/crypto/definitions.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>

#include "cert_meta_repository.h"
#include "definitions.h"
#include "model.h"

namespace CpDss {

class CertificatesService {
public:
    struct Opts {
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        KeyContainers::UsersInfoRepositoryNNPtr usersInfoRepo;
        Crypto::ProviderNNPtr cryptoProvider;
        CertMetaRepositoryNNPtr certMetaRepo;
        DB::ConnectionNNPtr dbConnection;
    };

    CertificatesService(Opts&& opts);

    std::vector<Certificate> getList(const ContextPtr& ctx);
    std::optional<Certificate> findByDssId(const ContextPtr& ctx, const IntID& id);

    struct PinValidateResult {
        bool isValid;
        std::optional<QString> errorDescription;
        int remaining;
    };

    PinValidateResult pinValidate(const ContextPtr& ctx, const IntID& id);

private:
    CertMeta getCertMetaByContainerId(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& containerId);

    Opts opts;
    std::mt19937 randomGenerator;
};

}
