#pragma once

#include <mutex>
#include <vector>

#include "../cert_meta_repository.h"

namespace CpDss {
namespace Mem {

class CertMetaRepository : public CpDss::CertMetaRepository {
public:
    std::optional<CertMeta> find(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id) override;
    bool existsByDssID(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id) override;
    std::optional<CertMeta> findByDssID(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id) override;
    void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const CertMeta& meta) override;

private:
    std::mutex m;
    std::vector<CertMeta> items;
};
}
}
