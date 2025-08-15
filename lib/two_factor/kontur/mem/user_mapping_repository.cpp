#include "user_mapping_repository.h"

namespace TwoFactor {
namespace Kontur {
namespace Mem {

void UserMappingRepository::saveKonturUserId(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& localUserId, const Id& konturUserId)
{
    idMapping[localUserId] = konturUserId;
}

std::optional<Id> UserMappingRepository::findKonturUserId(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& localUserId)
{
    auto it = idMapping.find(localUserId);
    return it == idMapping.end() ? std::nullopt : std::optional(it->second);
}

}
}
}
