#pragma once

#include <random>

#include <QJsonValue>

#include <lib/core/context.h>
#include <lib/core/types.h>
#include <lib/crypto/definitions.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>

#include "definitions.h"

namespace CpDss {

using IntID = qint64;

struct Certificate {
    IntID id;
    QString friendlyName;
    IntID certificateAuthorityID;
    QString certificateBase64;
    QString certificateType;
    QString cspID;
};

QJsonValue toJson(const Certificate& cert);

struct CertMeta {
    Id containerId;
    IntID dssId;
};

struct NewCertMeta {
    Id containerId;
};

class CertMetaRepository {
public:
    virtual ~CertMetaRepository();
    virtual std::optional<CertMeta> find(const DB::ROTransactionPtr& tx, const Id& id) = 0;
    // virtual std::optional<CertMeta> findByDssID(const DB::ROTransactionPtr& tx, const IntID& id) = 0;
    virtual bool existsByDssID(const DB::ROTransactionPtr& tx, const IntID& id) = 0;
    virtual void save(const CertMeta& meta) = 0;
};

class CertificatesService {
public:
    struct Opts {
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        Crypto::ProviderNNPtr cryptoProvider;
        CertMetaRepositoryNNPtr certMetaRepository;
        DB::ConnectionNNPtr dbConnection;
    };

    CertificatesService(Opts&& opts);

    std::vector<Certificate> getList(const ContextPtr& ctx);

private:
    CertMeta getCertMetaByContainerId(const Id& containerId);

    Opts opts;
    std::mt19937 randomGenerator;
};

}
