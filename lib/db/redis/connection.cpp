#include "connection.h"

#include <hiredis/hiredis.h>

#include <QLoggingCategory>

#include <lib/core/logger.h>

#include "context.h"
#include "executor.h"

namespace DB {
namespace Redis {

namespace {
Q_LOGGING_CATEGORY(log, "DB::Redis::Connection")
}

class Transaction : public RWTransaction {
public:
    Transaction(const ConnectionHolderPtr<Impl::ContextPtr>& connectionHolder)
        : connectionHolder(connectionHolder)
    {
    }
    void commit() override
    {
        // do nothing
    }
    void rollback() override
    {
        // do nothing
    }
    ConnectionHolderPtr<Impl::ContextPtr> connectionHolder;
};

Connection::Connection(const Opts& opts)
    : opts(opts)
    , pool(log,
          ConnectionPool<Impl::ContextPtr>::Opts {
              .size = opts.poolSize,
              .allocate = [this]() { return createRedisConnection(); },
          })
{
    Core::logInit(log, "<61949a3d>",
        {
            LOG_VAR(opts.hostName),
            LOG_VAR(opts.port),
            LOG_VAR(opts.username),
            LOG_VAR(opts.connectionTimeoutMs),
            LOG_VAR(opts.poolSize),
        });
}

ROTransactionPtr Connection::startROTransaction() { return startRWTransaction(); }

RWTransactionPtr Connection::startRWTransaction() { return std::make_shared<Transaction>(pool.getConnection()); }

ExecutorPtr Connection::getExecutor(const ROTransactionPtr& tx)
{
    auto redisTx = std::dynamic_pointer_cast<Transaction>(tx);
    if (!redisTx)
        throw Core::InternalErrorException("<059e1694> Transaction is not Redis");
    return std::make_shared<Executor>(redisTx->connectionHolder->connection);
}

void Connection::checkConnection()
{
    auto tx = startROTransaction();
    auto executor = getExecutor(tx);
    executor->execCommand("PING").checkForError();
}

Impl::ContextPtr Connection::createRedisConnection()
{
    auto host = opts.hostName.toLocal8Bit().toStdString();
    timeval timeout = {
        .tv_sec = opts.connectionTimeoutMs / 1000,
        .tv_usec = (opts.connectionTimeoutMs % 1000) * 1000,
    };
    auto c = redisConnectWithTimeout(host.c_str(), opts.port, timeout);
    if (!c)
        throw Core::InternalErrorException("<5f2516a3> Can't allocate redis context");

    auto ctx = std::make_shared<Impl::Context>(c);

    if (c->err)
        throw Core::InternalErrorException(QString("<af51cb88> Redis connection error: %1").arg(c->errstr));

    authorizeConnection(ctx);

    // функция переподключения, используется для переподключения при исполнении команды
    ctx->reconnect = [this, ctx] {
        auto newCtx = createRedisConnection();
        redisFree(ctx->ctx);
        ctx->ctx = newCtx->ctx;
    };

    return ctx;
}

void Connection::authorizeConnection(Impl::ContextPtr ctx)
{
    if (opts.password.isEmpty())
        return;
    Executor executor(ctx);
    if (!opts.username.isEmpty()) {
        auto u = opts.username.toStdString();
        auto p = opts.password.toStdString();
        executor.execCommand("AUTH %s %s", u.c_str(), p.c_str()).checkForError();
    } else {
        auto p = opts.password.toStdString();
        executor.execCommand("AUTH %s", p.c_str()).checkForError();
    }
}

}
}
