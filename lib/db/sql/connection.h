#pragma once

#include "../connection.h"

QT_FORWARD_DECLARE_CLASS(QSqlDatabase)

namespace DB {
namespace Sql {

class Connection : public DB::Connection {
public:
    struct Opts {
        QString driver;
        QString hostName;
        int port = 0;
        QString databaseName;
        QString userName;
        QString password;
    };
    Connection(const Opts& opts);

    ROTransactionPtr startROTransaction() override;
    RWTransactionPtr startRWTransaction() override;

    static const QSqlDatabase& getSqlDatabase(const ROTransactionPtr& tx);

private:
    QSqlDatabase getDatabase();

    Opts opts;
};

}
}
