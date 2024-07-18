#pragma once

#include <memory>

namespace DB {

class Connection;
using ConnectionPtr = std::shared_ptr<Connection>;

class ROTransaction;
using ROTransactionPtr = std::shared_ptr<ROTransaction>;

class RWTransaction;
using RWTransactionPtr = std::shared_ptr<RWTransaction>;

}
