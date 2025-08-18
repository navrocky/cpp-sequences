#pragma once

#include "../user_mapping_repository.h"

namespace TwoFactor {
namespace Kontur {
namespace Redis {

class UserMappingRepository : public TwoFactor::Kontur::UserMappingRepository {
public:
    void saveKonturUserId(
        const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& localUserId, const Id& konturUserId) override;
    std::optional<Id> findKonturUserId(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& localUserId) override;
};
}
}
}
