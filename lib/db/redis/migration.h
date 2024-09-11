#pragma once

#include <vector>

#include "../data_migration.h"

#include "definitions.h"

namespace DB {
namespace Redis {

class Migration : public DB::DataMigration {
public:
    virtual void apply(const ExecutorPtr& executor) = 0;
};

using Migrations = std::vector<std::unique_ptr<Migration>>;

}
}
