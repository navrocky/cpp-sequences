#pragma once

#include <optional>

#include <lib/core/definitions.h>
#include <lib/core/types.h>
#include <lib/db/definitions.h>

#include "definitions.h"
#include "model.h"

namespace CpDss {

struct CertMeta {
    Id containerId;
    IntID dssId;
};
bool operator==(const CertMeta& cm1, const CertMeta& cm2);

struct NewCertMeta {
    Id containerId;
};

class CertMetaRepository {
public:
    virtual ~CertMetaRepository();
    virtual std::optional<CertMeta> find(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id) = 0;
    virtual std::optional<CertMeta> findByDssID(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id)
        = 0;
    virtual bool existsByDssID(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id) = 0;
    virtual void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const CertMeta& meta) = 0;
};

}
