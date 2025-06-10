#include "connection.h"

#include <hiredis/hiredis.h>

#include <QLoggingCategory>

#include <lib/core/context.h>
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
              .allocate =
                  [this]() {
                      auto ctx = std::make_shared<Context>();
                      ctx->requestId = Core::RequestId::generate();
                      return createRedisConnection(ctx);
                  },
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

void Connection::checkConnection(const ContextPtr& ctx)
{
    auto tx = startROTransaction();
    auto executor = getExecutor(tx);
    executor->execCommand(ctx, "PING").checkForError();
}

Impl::ContextPtr Connection::createRedisConnection(const ContextPtr& ctx)
{
    auto host = opts.hostName.toLocal8Bit().toStdString();
    timeval timeout = {
        .tv_sec = opts.connectionTimeoutMs / 1000,
        .tv_usec = (opts.connectionTimeoutMs % 1000) * 1000,
    };
    auto c = redisConnectWithTimeout(host.c_str(), opts.port, timeout);
    if (!c)
        throw Core::InternalErrorException("<5f2516a3> Can't allocate redis context");

    auto connCtx = std::make_shared<Impl::Context>(c);

    if (c->err)
        throw Core::InternalErrorException(QString("<af51cb88> Redis connection error: %1").arg(c->errstr));

    authorizeConnection(ctx, connCtx);

    // функция переподключения, используется для переподключения при исполнении команды
    connCtx->reconnect = [this, connCtx, ctx] {
        auto newCtx = createRedisConnection(ctx);
        redisFree(connCtx->ctx);
        connCtx->ctx = newCtx->ctx;
    };

    return connCtx;
}

void Connection::authorizeConnection(const ContextPtr& ctx, Impl::ContextPtr connCtx)
{
    if (opts.password.isEmpty())
        return;
    Executor executor(connCtx);
    if (!opts.username.isEmpty()) {
        auto u = opts.username.toStdString();
        auto p = opts.password.toStdString();
        executor.execCommand(ctx, "AUTH %s %s", u.c_str(), p.c_str()).checkForError();
    } else {
        auto p = opts.password.toStdString();
        executor.execCommand(ctx, "AUTH %s", p.c_str()).checkForError();
    }
}

}
}
