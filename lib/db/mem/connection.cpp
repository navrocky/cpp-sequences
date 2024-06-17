#include "connection.h"

#include <lib/core/exception.h>

namespace DB {
namespace Mem {

class Transaction : public DB::RWTransaction {
public:
    void commit() override { }
    void rollback() override { }
};

DB::ROTransactionPtr Connection::startROTransaction() { return std::make_shared<Transaction>(); }

DB::RWTransactionPtr Connection::startRWTransaction() { return std::make_shared<Transaction>(); }

}
}
