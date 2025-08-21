#pragma once

#include <optional>

#include <lib/core/definitions.h>
#include <lib/core/types.h>
#include <lib/db/definitions.h>

namespace TwoFactor {
namespace Kontur {

class UserMappingRepository {
public:
    virtual ~UserMappingRepository() { }
    virtual void saveKonturUserId(
        const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& localUserId, const Id& konturUserId)
        = 0;
    virtual std::optional<Id> findKonturUserId(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& localUserId)
        = 0;
};

}
}
