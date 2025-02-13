#pragma once

#include <map>
#include <memory>
#include <queue>

#include <QLoggingCategory>
#include <QMutex>

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

namespace DB {

template <typename T>
class ConnectionHolder {
public:
    using Logger = const QLoggingCategory& (*)();

    ConnectionHolder(T& connection, std::function<void()>&& onDestroy, std::function<void()>&& onInvalidate)
        : connection(connection)
        , onDestroy(std::move(onDestroy))
        , onInvalidate(std::move(onInvalidate))
    {
    }

    ~ConnectionHolder() { onDestroy(); }

    T& connection;

    void invalidate() { onInvalidate(); }

private:
    int index;
    std::function<void()> onDestroy;
    std::function<void()> onInvalidate;
};

template <typename T>
using ConnectionHolderPtr = std::shared_ptr<ConnectionHolder<T>>;

using ConnectionId = int;

template <typename Connection>
class ConnectionPool {
public:
    using Logger = const QLoggingCategory& (*)();

    struct Opts {
        size_t size = 10;
        bool canGrow = true;
        std::function<Connection()> allocate;
        std::function<void(const Connection&)> close;
    };

    ConnectionPool(Logger logger, const Opts& opts = Opts())
        : opts(opts)
        , logger(logger)
    {
    }

    ~ConnectionPool()
    {
        if (acquiredConnections > 0)
            qCCritical(logger) << "<16a45579> Acquired connections exists";

        for (auto id : connections >> mapToVector([](const auto& p) { return p.first; })) {
            closeConnection(id);
        }
    }

    ConnectionHolderPtr<Connection> getConnection()
    {
        QMutexLocker lock(&mutex);
        ConnectionId id;
        if (!freeConnections.empty()) {
            id = freeConnections.front();
            freeConnections.pop();
        } else {
            id = allocateConnection();
        }
        acquiredConnections++;

        auto it = connections.find(id);
        if (it == connections.end())
            throw Core::InternalErrorException("<c88d6405>");

        return std::make_shared<ConnectionHolder<Connection>>(
            it->second, [this, id]() { releaseConnection(id); }, [this, id]() { invalidateConnection(id); });
    }

private:
    void releaseConnection(ConnectionId id)
    {
        QMutexLocker lock(&mutex);
        if (acquiredConnections > 0)
            acquiredConnections--;
        else
            throw Core::InternalErrorException(
                "<7259d982> There are more released connections than acquired connections");

        if (connections.find(id) == connections.end())
            return;

        if (connections.size() > opts.size) {
            closeConnection(id);
        } else {
            freeConnections.push(id);
        }
    }

    void invalidateConnection(ConnectionId id)
    {
        QMutexLocker lock(&mutex);
        closeConnection(id);
    }

    ConnectionId allocateConnection()
    {
        if (!opts.canGrow && connections.size() >= opts.size)
            throw Core::InternalErrorException("<172423ef> Connection limit reached");
        auto id = ++lastConnectionId;
        connections.insert({ id, opts.allocate() });
        return id;
    }

    void closeConnection(const ConnectionId& id)
    {
        auto it = connections.find(id);
        if (it == connections.end())
            throw Core::InternalErrorException("<b16e6ba2>");
        if (opts.close)
            opts.close(it->second);
        connections.erase(id);
    }

    QMutex mutex;

    Opts opts;
    std::map<ConnectionId, Connection> connections;
    std::queue<ConnectionId> freeConnections;
    ConnectionId lastConnectionId = 0;
    int acquiredConnections = 0;
    Logger logger;
};

}
