#pragma once

#include <lib/core/std_tools.h>

#include "definitions.h"

namespace DB {

class ROTransaction {
public:
    virtual ~ROTransaction() { }
};

class RWTransaction : public ROTransaction {
public:
    virtual void commit() = 0;
    virtual void rollback() = 0;
};

class Connection {
public:
    virtual ~Connection() { }
    virtual ROTransactionPtr startROTransaction() = 0;
    virtual RWTransactionPtr startRWTransaction() = 0;
};

template <typename F, typename R = typename std::invoke_result<F, ROTransactionPtr>::type>
R runWithROTransaction(const ConnectionNNPtr& db, const F& block)
{
    auto tx = db->startROTransaction();
    return block(tx);
}

template <typename F, typename R = typename std::invoke_result<F, ROTransactionPtr>::type>
R runWithROTransaction(const ConnectionPtr& db, const F& block)
{
    return runWithROTransaction(cpp::check_not_null(db), block);
}

template <typename F, typename R = typename std::invoke_result<F, RWTransactionPtr>::type,
    typename std::enable_if<std::is_void<R>::value, bool>::type = true>
void runWithRWTransaction(const ConnectionNNPtr& db, const F& block)
{
    auto tx = db->startRWTransaction();
    try {
        block(tx);
        tx->commit();
    } catch (...) {
        tx->rollback();
        throw;
    }
}

template <typename F, typename R = typename std::invoke_result<F, RWTransactionPtr>::type,
    typename std::enable_if<std::is_void<R>::value, bool>::type = true>
void runWithRWTransaction(const ConnectionPtr& db, const F& block)
{
    return runWithRWTransaction(cpp::check_not_null(db), block);
}

template <typename F, typename R = typename std::invoke_result<F, RWTransactionPtr>::type,
    typename std::enable_if<!std::is_void<R>::value, bool>::type = true>
R runWithRWTransaction(const ConnectionNNPtr& db, const F& block)
{
    auto tx = db->startRWTransaction();
    try {
        R result = block(tx);
        tx->commit();
        return result;
    } catch (...) {
        tx->rollback();
        throw;
    }
}

template <typename F, typename R = typename std::invoke_result<F, RWTransactionPtr>::type,
    typename std::enable_if<!std::is_void<R>::value, bool>::type = true>
R runWithRWTransaction(const ConnectionPtr& db, const F& block)
{
    return runWithRWTransaction(cpp::check_not_null(db), block);
}

}
