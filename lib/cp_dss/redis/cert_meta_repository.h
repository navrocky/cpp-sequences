#pragma once

#include "../cert_meta_repository.h"

namespace CpDss {
namespace Redis {

class CertMetaRepository : public CpDss::CertMetaRepository {
public:
    std::optional<CertMeta> find(const DB::ROTransactionPtr& tx, const Id& id) override;
    bool existsByDssID(const DB::ROTransactionPtr& tx, const IntID& id) override;
    std::optional<CertMeta> findByDssID(const DB::ROTransactionPtr& tx, const IntID& id) override;
    void save(const DB::RWTransactionPtr& tx, const CertMeta& meta) override;
};
}
}
