#pragma once

#include <optional>
#include <set>
#include <string>

#include <QString>
#include <QVariant>

#include <lib/core/paging.h>
#include <lib/core/std_tools.h>
#include <lib/core/types.h>
#include <lib/core/variant_tools.h>

#include "definitions.h"
#include "executor.h"

namespace DB {
namespace Redis {

QString escapeKeyValueQStr(const QString& v);
std::string escapeKeyValue(const QString& v);

using IdSet = std::set<Id>;
using OptionalIdSet = std::optional<IdSet>;

/// Создание ключа сущности
std::string createEntityKey(const QString& collection, const Id& id);

/// Получение сущности по ID
CommandPtr cmdGetEntity(const QString& collection, const Id& id, const std::vector<std::string>& fields);

/// Создание команды на удаление сущности
CommandPtr cmdDeleteEntity(const QString& collection, const Id& id);

/// Индексы

/// Создание команды на добавление записи в индекс
CommandPtr cmdAddToIndex(const QString& collection, const Id& id, const QString& fieldName, const QString& fieldValue);

/// Создание команды на удаление записи из индекса
CommandPtr cmdRemoveFromIndex(
    const QString& collection, const Id& id, const QString& fieldName, const QString& fieldValue);

/// Создание команды на получение списка ID по значению поля из индекса
CommandPtr cmdFindInIndex(const QString& collection, const QString& fieldName, const QString& fieldValue);

/// Получение списка ID из ответа команды
std::set<Id> getIdFromIndexFindResult(const QVariant& findResult);

/// Объединение списков ID по AND. Если targetIds пустой, то инициализируется списком ids.
void intersectIds(std::optional<IdSet>& targetIds, const IdSet& ids);

/// Загружает из указанного индекса по значению поля список ID и пересекает его с переданным targetIds
void intersectIdsByIndexValue(const ContextPtr& ctx, const ExecutorPtr& executor, std::optional<IdSet>& targetIds,
    const QString& collection, const QString& fieldName, const QString& fieldValue);

template <typename T>
using RowToEntityMapper = std::function<std::optional<T>(const QVariant& row)>;

using GetEntityCommandFactory = std::function<CommandPtr(const Id& id)>;

using ScanConsumer = std::function<bool(const QVariantList&)>;

/// Выполнение команды SCAN
void scan(const ContextPtr& ctx, const ExecutorPtr& executor, const std::string& pattern, const ScanConsumer& consumer);

/// Оставляет ID существующих сущностей
IdSet filterExistingIds(
    const ContextPtr& ctx, const ExecutorPtr& executor, const QString& collection, const IdSet& ids);

/// Загрузка сущностей по списку ID
template <typename T>
std::vector<T> loadEntitiesByIds(const ContextPtr& ctx, const ExecutorPtr& executor,
    const GetEntityCommandFactory& commandFactory, const RowToEntityMapper<T>& mapper, const std::vector<Id>& ids)
{
    auto commands = ids >> mapToVector([&](const Id& id) { return commandFactory(id); });
    executor->execCommandsAndCheckForError(ctx, commands);

    std::vector<T> res;
    for (const auto& c : commands) {
        auto ent = mapper(c->reply->getValue());
        if (ent)
            res.push_back(*ent);
    }
    return res;
}

/// Загрузка ID всех сущностей постранично, используя SCAN
std::vector<Id> loadEntitiesIds(const ContextPtr& ctx, const ExecutorPtr& executor, const QString& collection,
    const GetEntityCommandFactory& commandFactory, const Paging& paging);

/// Загрузка все сущностей постранично, используя SCAN
template <typename T>
std::vector<T> loadAllEntities(const ContextPtr& ctx, const ExecutorPtr& executor, const QString& collection,
    const GetEntityCommandFactory& commandFactory, const RowToEntityMapper<T>& mapper, const Paging& paging)
{
    auto ids = loadEntitiesIds(ctx, executor, collection, commandFactory, paging);
    return loadEntitiesByIds(ctx, executor, commandFactory, mapper, ids);
}

/// Универсальная функция для загрузки сущностей, используя список ID, если передан, иначе выбираются все подряд
template <typename T>
std::vector<T> loadEntities(const ContextPtr& ctx, const ExecutorPtr& executor, const QString& collection,
    const GetEntityCommandFactory& commandFactory, const RowToEntityMapper<T>& mapper,
    const OptionalIdSet& ids = std::nullopt, const Paging& paging = Paging())
{
    if (ids) {
        auto idsPage = getPage(*ids >> toVector(), paging);
        return loadEntitiesByIds(ctx, executor, commandFactory, mapper, idsPage);
    } else {
        return loadAllEntities(ctx, executor, collection, commandFactory, mapper, paging);
    }
}

/// Универсальная функция для загрузки сущности по ID
template <typename T>
std::optional<T> loadEntity(const ContextPtr& ctx, const ExecutorPtr& executor, const QString& collection,
    const GetEntityCommandFactory& commandFactory, const RowToEntityMapper<T>& rowToEntityMapper, const Id& id)
{
    return rowToEntityMapper(executor->execCommand(ctx, commandFactory(id)).checkForError().getValue());
}

}
}
