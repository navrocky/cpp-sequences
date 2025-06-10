#include "cert_meta_repository.h"

using namespace std;

namespace CpDss {
namespace Mem {

std::optional<CertMeta> CertMetaRepository::find(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id)
{
    unique_lock<mutex> l(m);
    auto it = find_if(items.begin(), items.end(), [&](const auto& cm) { return cm.containerId == id; });
    return it != items.end() ? optional(*it) : nullopt;
}

bool CertMetaRepository::existsByDssID(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id)
{
    unique_lock<mutex> l(m);
    auto it = find_if(items.begin(), items.end(), [&](const auto& cm) { return cm.dssId == id; });
    return it != items.end();
}

std::optional<CertMeta> CertMetaRepository::findByDssID(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id)
{
    unique_lock<mutex> l(m);
    auto it = find_if(items.begin(), items.end(), [&](const auto& cm) { return cm.dssId == id; });
    return it != items.end() ? optional(*it) : nullopt;
}

void CertMetaRepository::save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const CertMeta& meta)
{
    unique_lock<mutex> l(m);
    auto it = find_if(items.begin(), items.end(), [&](const auto& cm) { return cm.containerId == meta.containerId; });
    if (it != items.end())
        return;
    items.push_back(meta);
}
}

}
