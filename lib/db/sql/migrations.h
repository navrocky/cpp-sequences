#include <memory>
#include <vector>

#include "migration.h"

namespace DB {
namespace Sql {

using Migrations = std::vector<std::unique_ptr<Migration>>;

Migrations getMigrations();

}
}
