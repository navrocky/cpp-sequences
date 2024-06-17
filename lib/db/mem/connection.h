#pragma once

#include <lib/db/connection.h>

namespace DB {
namespace Mem {

class Connection : public DB::Connection {
public:
    DB::ROTransactionPtr startROTransaction() override;
    DB::RWTransactionPtr startRWTransaction() override;
};

}
}
