// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#ifdef USE_SQL_STORAGE

#include <lib/audit/sql_log_backend.h>
#include <lib/db/connection.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

#include <QSqlQuery>
#endif

#include "../mocks/mocked_entities.h"
#include "../tools.h"

#ifdef USE_SQL_STORAGE
using namespace DB::Sql;

TEST_CASE("Audit: SQL backend", "[audit]")
{
    auto connection = createTestSqlConnection();

    Audit::SqlLogBackend log(Audit::SqlLogBackend::Opts {
        .dbConnection = cpp::check_not_null(connection),
        .tableName = "audit",
    });

    auto ctx = mockContext();

    DB::runWithRWTransaction(connection, [](auto tx) {
        auto db = Connection::getSqlDatabase(tx);
        checkQueryResult(QSqlQuery("CREATE TABLE audit("
                                   "id VARCHAR(32) PRIMARY KEY, "
                                   "kind VARCHAR NOT NULL, "
                                   "user_uid VARCHAR, "
                                   "user_login VARCHAR, "
                                   "created_at TIMESTAMP with time zone  NOT NULL, "
                                   "extra JSONB)",
            db));
    });

    log.logAction(ctx,
        { .id = "1234",
            .createdAt = QDateTime::currentDateTime(),
            .kind = "some_action",
            .userId = "12345678",
            .userLogin = "user",
            .userEmail = "user@example.com",
            .data = {
                { "some",
                    QVariantMap {
                        { "tree", QVariantList { "data" } },
                    } },
            } });
}
#endif
