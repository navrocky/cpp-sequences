#include "migrations.h"

#include "migrations/202405031200_initial.h"
#include "migrations/202410031200_add_cp_dss_cert_meta.h"
#include "migrations/202410111200_add_container_type.h"

namespace DB {
namespace Sql {

Migrations getMigrations()
{
    Migrations migrations;
    migrations.emplace_back(new Migration202405031200_initial());
    migrations.emplace_back(new Migration202410031200_add_cp_dss_cert_meta());
    migrations.emplace_back(new Migration202410111200_add_container_type());
    return migrations;
}

}
}
