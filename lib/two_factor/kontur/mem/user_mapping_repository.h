#pragma once

#include <map>

#include "../user_mapping_repository.h"

namespace TwoFactor {
namespace Kontur {
namespace Mem {

class UserMappingRepository : public TwoFactor::Kontur::UserMappingRepository {
public:
    void saveKonturUserId(
        const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& localUserId, const Id& konturUserId) override;
    std::optional<Id> findKonturUserId(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& localUserId) override;

private:
    std::map<Id, Id> idMapping;
};

}
}
}
