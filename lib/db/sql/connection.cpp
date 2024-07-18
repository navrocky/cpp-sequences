#include "connection.h"

#include <QLoggingCategory>
#include <QSqlDatabase>
#include <QSqlError>
#include <QString>
#include <QUuid>

#include "tools.h"

namespace DB {
namespace Sql {

namespace {
Q_LOGGING_CATEGORY(log, "DB::Sql::Connection")
}

class ConnectionRemover {
public:
    ConnectionRemover(const QString& connectionName)
        : connectionName(connectionName)
    {
    }
    ~ConnectionRemover() { QSqlDatabase::removeDatabase(connectionName); }

private:
    QString connectionName;
};

class SqlROTransaction : public DB::ROTransaction, ConnectionRemover {
public:
    SqlROTransaction(const QSqlDatabase& db)
        : ConnectionRemover(db.connectionName())
        , db(db)
    {
    }

    ~SqlROTransaction() override { }

    QSqlDatabase db;
};

class SqlRWTransaction : public SqlROTransaction, public RWTransaction {
public:
    SqlRWTransaction(const QSqlDatabase& db)
        : SqlROTransaction(db)
    {
        if (!this->db.transaction())
            throw Exception("<9f22a972> Cannot start transaction", db.lastError());
    }

    void commit() override
    {
        if (!db.commit())
            throw Exception("<ba7f39ed> Cannot commit transaction", db.lastError());
    }

    void rollback() override
    {
        if (!db.rollback())
            throw Exception("<488378ca> Cannot rollback transaction", db.lastError());
    }
};

Connection::Connection(const Opts& opts)
    : opts(opts)
{
    qCDebug(log).noquote() << QString(
        "<698c4a86> Initialized with: driver=%1, hostName=%2, port=%3, database=%4, user=%5")
                                  .arg(opts.driver, opts.hostName, QString::number(opts.port), opts.databaseName,
                                      opts.userName);
}

ROTransactionPtr Connection::startROTransaction() { return std::make_shared<SqlROTransaction>(getDatabase()); }

RWTransactionPtr Connection::startRWTransaction() { return std::make_shared<SqlRWTransaction>(getDatabase()); }

const QSqlDatabase& Connection::getSqlDatabase(const ROTransactionPtr& tx)
{
    auto sqlTx = std::dynamic_pointer_cast<SqlROTransaction>(tx);
    if (!sqlTx)
        throw Core::InternalErrorException("<b6414c2b> Transaction is not SQL");
    return sqlTx->db;
}

QSqlDatabase Connection::getDatabase()
{
    auto connectionName = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QSqlDatabase db = QSqlDatabase::addDatabase(opts.driver, connectionName);
    db.setHostName(opts.hostName);
    db.setPort(opts.port);
    db.setDatabaseName(opts.databaseName);
    db.setUserName(opts.userName);
    db.setPassword(opts.password);
    bool ok = db.open();
    if (!ok) {
        throw Core::InternalErrorException(QString("<68a357cc> Cannot open database: %1").arg(db.lastError().text()));
    }
    return db;
}

}
}
