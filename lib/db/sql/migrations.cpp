#include "migrations.h"

#include "migrations/202405031200_initial.h"

namespace DB {
namespace Sql {

Migrations getMigrations()
{
    Migrations migrations;
    migrations.emplace_back(new Migration202405031200_initial());
    return migrations;
}

}
}
