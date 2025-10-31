#include "tools.h"

#include <QCryptographicHash>
#include <QString>

#include <lib/core/std_tools.h>
#include <lib/core/variant_tools.h>

#include "executor.h"

using namespace Core;

namespace DB {
namespace Redis {

QString getSha256(const QString& s)
{
    return QCryptographicHash::hash(s.toUtf8(), QCryptographicHash::Sha256)
        .toBase64(QByteArray::OmitTrailingEquals | QByteArray::Base64UrlEncoding);
}

QString escapeKeyValueQStr(const QString& v)
{
    auto res = v;
    for (int i = res.size() - 1; i >= 0; i--) {
        auto ch = res[i];
        if (ch <= ' ' || ch == ':' || ch == '\'' || ch == '"' || ch == '%' || ch == '\\' || ch == '*' || ch == '#'
            || ch == '?' || ch == '[' || ch == ']') {
            res.remove(i, 1);
            static_assert(sizeof(decltype(ch.unicode())) == 2);
            res.insert(i, QString("#%1").arg(ch.unicode(), 4, 16, QLatin1Char('0')));
        }
    }
    return res;
}

std::string escapeKeyValue(const std::string& v) { return escapeKeyValue(QString::fromStdString(v)); }
std::string escapeKeyValue(const QString& v) { return escapeKeyValueQStr(v).toStdString(); }

std::string createEntityKey(const QString& collection, const Id& id)
{
    return QString("%1:entities:%2").arg(collection).arg(id).toStdString();
}

CommandPtr cmdGetEntity(const QString& collection, const Id& id, const std::vector<std::string>& fields)
{
    auto f = QString("HMGET %s %1").arg(fields >> joinToString(" ")).toStdString();
    auto key = createEntityKey(collection, id);
    return cmd(f.c_str(), key.c_str());
}

CommandPtr cmdDeleteEntity(const QString& collection, const Id& id)
{
    auto key = createEntityKey(collection, id);
    return cmd("DEL %s", key.c_str());
}

std::string createIndexKey(const QString& collection, const QString& fieldName, const QString& fieldValue)
{
    return QString("%1:indexes:%2:%3")
        .arg(escapeKeyValueQStr(collection), escapeKeyValueQStr(fieldName), escapeKeyValueQStr(getSha256(fieldValue)))
        .toStdString();
}

CommandPtr cmdAddToIndex(const QString& collection, const Id& id, const QString& fieldName, const QString& fieldValue)
{
    auto idStr = id.toStdString();

    auto key = createIndexKey(collection, fieldName, fieldValue);
    return cmd("SADD %s %s", key.c_str(), idStr.c_str());
}

CommandPtr cmdRemoveFromIndex(
    const QString& collection, const Id& id, const QString& fieldName, const QString& fieldValue)
{
    auto idStr = id.toStdString();
    auto key = createIndexKey(collection, fieldName, fieldValue);
    return cmd("SREM %s %s", key.c_str(), idStr.c_str());
}

CommandPtr cmdFindInIndex(const QString& collection, const QString& fieldName, const QString& fieldValue)
{
    auto key = createIndexKey(collection, fieldName, fieldValue);
    return cmd("SMEMBERS %s", key.c_str());
}

std::set<QString> getIdFromIndexFindResult(const QVariant& findResult)
{
    return findResult >> Core::as<QList<QVariant>>() >> mapToVector([](auto v) { return v >> as<QString>(); })
        >> toSet();
}

void intersectIds(std::optional<IdSet>& targetIds, const IdSet& ids)
{
    if (targetIds)
        *targetIds &= ids;
    else
        targetIds = ids;
}

IdSet filterExistingIds(const ContextPtr& ctx, const ExecutorPtr& executor, const QString& collection, const IdSet& ids)
{
    auto commands = ids >> mapToVector([&](const auto& id) {
        auto key = createEntityKey(collection, id);
        auto c = cmd("EXISTS %s", key.c_str());
        c->meta = id;
        return c;
    });
    executor->execCommandsAndCheckForError(ctx, commands);
    IdSet result;
    for (const auto& c : commands) {
        auto exists = (c->reply->getValue() >> as<int>()) == 1;
        if (exists)
            result.insert(c->meta >> as<Id>());
    }
    return result;
}

void intersectIdsByIndexValue(const ContextPtr& ctx, const ExecutorPtr& executor, std::optional<IdSet>& targetIds,
    const QString& collection, const QString& fieldName, const QString& fieldValue)
{
    auto ids = executor->execCommand(ctx, cmdFindInIndex(collection, fieldName, fieldValue)).checkForError().getValue()
        >> as<QVariantList>() >> mapToVector([](auto v) { return v >> as<Id>(); }) >> toSet();
    intersectIds(targetIds, ids);
}

void scan(const ContextPtr& ctx, const ExecutorPtr& executor, const std::string& pattern, const ScanConsumer& consumer)
{
    using namespace Core;
    int cursor = 0;
    while (true) {
        auto r = executor->execCommand(ctx, "SCAN %d MATCH %s", cursor, pattern.c_str()).checkForError().getValue();
        auto list = r >> as<QVariantList>();
        cursor = list[0] >> as<int>();
        auto varList = list[1] >> as<QVariantList>();
        if (!varList.empty() && !consumer(varList))
            break;
        if (cursor == 0)
            break;
    }
}

std::vector<Id> loadEntitiesIds(const ContextPtr& ctx, const ExecutorPtr& executor, const QString& collection,
    const GetEntityCommandFactory& commandFactory, const Paging& paging)
{
    using namespace Core;

    auto pattern = createEntityKey(collection, "*");

    int toSkip = paging.from;
    std::vector<Id> ids;

    scan(ctx, executor, pattern, [&](const QVariantList& list) {
        for (const auto& v : list) {
            if (toSkip > 0) {
                toSkip--;
                continue;
            }
            auto s = v >> as<QString>();
            auto id = s.split(":")[2];
            if (id.isEmpty())
                throw Core::InternalErrorException("<c80bd6c3>");
            ids.push_back(id);
            if (paging.limit >= 0 && ids.size() >= (size_t)paging.limit)
                return false;
        }
        return true;
    });

    return ids;
}

}
}
