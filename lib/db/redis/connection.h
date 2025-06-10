#pragma once

#include <lib/core/definitions.h>
#include <lib/db/connection.h>
#include <lib/db/connection_pool.h>

#include "definitions.h"

namespace DB {
namespace Redis {

class Connection : public DB::Connection {
public:
    struct Opts {
        QString hostName = "localhost";
        QString username;
        QString password;
        int port = 6379;
        size_t poolSize = 5;
        int connectionTimeoutMs = 10000;
    };

    Connection(const Opts& opts);

    ROTransactionPtr startROTransaction() override;
    RWTransactionPtr startRWTransaction() override;

    static ExecutorPtr getExecutor(const ROTransactionPtr& tx);

    void checkConnection(const ContextPtr& ctx);

private:
    Impl::ContextPtr createRedisConnection(const ContextPtr& ctx);
    void authorizeConnection(const ContextPtr& ctx, Impl::ContextPtr connCtx);

    Opts opts;
    ConnectionPool<Impl::ContextPtr> pool;
};
}
}
