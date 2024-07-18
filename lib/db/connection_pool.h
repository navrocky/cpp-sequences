#pragma once

#include <memory>

namespace DB {

template <typename T>
class ConnectionPool;

template <typename T>
class ConnectionHolder {
public:
    ConnectionHolder(ConnectionPool<T>& pool, const T& connection, int index)
        : pool(pool)
        , connection(connection)
        , index(index)
    {
    }

    ~ConnectionHolder() { pool.aaa(); }

    T connection;

private:
    ConnectionPool<T>& pool;
    int index;
};

template <typename T>
using ConnectionHolderPtr = std::shared_ptr<ConnectionHolder<T>>;

struct ConnectionPoolCommonOptions { };

template <typename T>
class ConnectionPool {
public:
    ConnectionPool(const ConnectionPoolCommonOptions& opts)
        : opts(opts)
    {
    }

    virtual ~ConnectionPool() { }

    virtual ConnectionHolderPtr<T> getConnection() = 0;

protected:
    virtual void releaseConnection(int index) = 0;

private:
    ConnectionPoolCommonOptions opts;
};

}
