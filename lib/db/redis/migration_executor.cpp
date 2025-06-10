#include "migration_executor.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>
#include <lib/core/variant_tools.h>
#include <lib/db/connection.h>

#include "connection.h"
#include "executor.h"

using namespace Core;

namespace DB {
namespace Redis {

namespace {
Q_LOGGING_CATEGORY(log, "DB::Redis::MigrationExecutor")
}

MigrationExecutor::MigrationExecutor(const DB::ConnectionPtr& connection, const QString& migrationsTableName)
    : DB::MigrationExecutor<Migration>(log, connection, migrationsTableName)
{
}

void MigrationExecutor::clearDb(const ContextPtr& ctx)
{
    runWithRWTransaction(connection, [ctx](auto tx) {
        ExecutorPtr executor = Connection::getExecutor(tx);
        auto keys = executor->execCommand(ctx, "KEYS *").checkForError().getValue() >> as<QList<QVariant>>();
        auto commands = keys >> mapToVector([](auto key) {
            auto s = key >> as<std::string>();
            return cmd("DEL %s", s.c_str());
        });
        executor->execCommandsAndCheckForError(ctx, commands);
    });
}

std::optional<DataMigration::Descriptor> MigrationExecutor::findMigrationByKey(
    const ROTransactionPtr& tx, const QString& key)
{
    throw TODOException("<ecb0b608>");
}

void MigrationExecutor::saveMigration(const RWTransactionPtr& tx, const DataMigration::Descriptor& d)
{
    throw TODOException("<d6591d36>");
}

bool MigrationExecutor::hasNewerMigrations(const ROTransactionPtr& tx, const QString& key)
{
    throw TODOException("<0ba8cef7>");
}

void MigrationExecutor::applyMigration(const RWTransactionPtr& tx, Migration* migration)
{
    throw TODOException("<86cc786d>");
}

}
}
