#pragma once

#include <memory>
#include <vector>

#include <QSqlDatabase>

#include "../data_migration.h"

namespace DB {
namespace Sql {

class Migration : public DB::DataMigration {
public:
    virtual void apply(const QSqlDatabase& db) = 0;
};

using Migrations = std::vector<std::unique_ptr<Migration>>;

}
}
