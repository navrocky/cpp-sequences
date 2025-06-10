// clazy:excludeall=non-pod-global-static

#include <hiredis/hiredis.h>

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/core/finalize.h>
#include <lib/core/variant_tools.h>
#include <lib/db/redis/connection.h>
#include <lib/db/redis/executor.h>
#include <lib/db/redis/tools.h>

#include "../mocks/mocked_entities.h"
#include "../tools.h"

using namespace DB::Redis;
using namespace Core;

void runWithExecutor(const DB::ConnectionPtr& conn, const std::function<void(ExecutorPtr)>& block)
{
    DB::runWithRWTransaction(conn, [&](const auto& tx) {
        ExecutorPtr executor = DB::Redis::Connection::getExecutor(tx);
        block(executor);
    });
}

TEST_CASE("Redis: low level connection", "[redis]")
{
    auto opts = createEnvConfigNode();
    auto dbOpts = opts["redis"];
    auto hostName = dbOpts["host"].getOrDefault<QString>("localhost").toStdString();
    auto port = dbOpts["port"].getOrDefault<int>(26379);

    auto ctx = redisConnect(hostName.c_str(), port);
    finalize { redisFree(ctx); };

    SECTION("Simple command: PING")
    {
        auto reply = (redisReply*)redisCommand(ctx, "PING");
        REQUIRE(reply);
        finalize { freeReplyObject(reply); };
        REQUIRE(reply->type == REDIS_REPLY_STATUS);
        REQUIRE(std::string(reply->str) == "PONG");
    }

    SECTION("Simple command: SET")
    {
        auto reply = (redisReply*)redisCommand(ctx, "SET %s %s", "key", "value");
        REQUIRE(reply);
        finalize { freeReplyObject(reply); };
        REQUIRE(reply->type == REDIS_REPLY_STATUS);
        REQUIRE(std::string(reply->str) == "OK");
    }

    SECTION("Pipelined command")
    {
        REQUIRE(redisAppendCommand(ctx, "PING") == REDIS_OK);

        char* formatted;
        int res = redisFormatCommand(&formatted, "SET %s %s", "foo", "hello world");
        finalize { free(formatted); };

        REQUIRE(res >= 0);
        REQUIRE(redisAppendFormattedCommand(ctx, formatted, res) == REDIS_OK);

        {
            redisReply* reply;
            REQUIRE(redisGetReply(ctx, (void**)&reply) == REDIS_OK);
            finalize { freeReplyObject(reply); };
            REQUIRE(reply->type == REDIS_REPLY_STATUS);
            REQUIRE(std::string(reply->str) == "PONG");
        }

        {
            redisReply* reply;
            REQUIRE(redisGetReply(ctx, (void**)&reply) == REDIS_OK);
            finalize { freeReplyObject(reply); };
            REQUIRE(reply->type == REDIS_REPLY_STATUS);
            REQUIRE(std::string(reply->str) == "OK");
        }
    }
}

TEST_CASE("Redis: connection", "[redis]")
{
    auto conn = createTestRedisConnection();
    auto ctx = std::make_shared<Context>();

    SECTION("PING command")
    {
        runWithExecutor(conn, [ctx](const auto& executor) {
            auto r = executor->execCommand(ctx, "PING");
            REQUIRE(r.getValue().toString().toStdString() == "PONG");
        });
    }

    SECTION("Pipelined save and read string")
    {
        runWithExecutor(conn, [ctx](const auto& executor) {
            auto setCmd = cmd("SET %s %s", "test", "Test message");
            auto getCmd = cmd("GET test");
            executor->execCommands(ctx, { setCmd, getCmd });
            REQUIRE(setCmd->reply.value().getValue().toString().toStdString() == "OK");
            REQUIRE(getCmd->reply.value().getValue().toString().toStdString() == "Test message");
        });
    }

    SECTION("Save hash and find by id")
    {
        runWithExecutor(conn, [ctx](const auto& executor) {
            auto id = "1";
            auto model = "Deimos";
            auto brand = "Ergonom";
            auto setCmd = cmd("HSET bike:%s model %s brand %s", id, model, brand);
            auto getCmd = cmd("HMGET bike:%s model brand", id);
            executor->execCommands(ctx, { setCmd, getCmd });
            setCmd->reply->checkForError();
            getCmd->reply->checkForError();
            auto v = getCmd->reply->getValue();
            REQUIRE(v.type() == QVariant::List);
            QString fields = v.toList() >> mapToVector([](const auto& v) { return v.toString(); }) >> joinToString(",");
            REQUIRE(fields.toStdString() == "Deimos,Ergonom");
        });
    }
}

TEST_CASE("Redis: indexes", "[redis]")
{
    auto conn = createTestRedisConnection();
    auto collection = "users";
    auto field = "name";
    auto ctx = std::make_shared<Context>();

    SECTION("Insert to index, search and remove")
    {
        runWithExecutor(conn, [&](const ExecutorPtr& executor) {
            auto id1 = mockId();
            auto id2 = mockId();
            auto id3 = mockId();

            // insert
            executor->execCommandsAndCheckForError(ctx,
                {
                    cmdAddToIndex(collection, id1, field, "John"),
                    cmdAddToIndex(collection, id2, field, "Bob"),
                    cmdAddToIndex(collection, id3, field, "Alice"),
                });

            // search
            auto findCommand = cmdFindInIndex(collection, field, "John");
            executor->execCommandsAndCheckForError(ctx, { findCommand });
            auto list = getIdFromIndexFindResult(findCommand->reply->getValue());

            auto v = list >> firstOrNull();
            REQUIRE((list >> firstOrNull())->toStdString() == id1.toStdString());

            // remove
            executor->execCommandsAndCheckForError(ctx, { cmdRemoveFromIndex(collection, id1, field, "John") });

            executor->execCommandsAndCheckForError(ctx, { findCommand });
            auto list2 = getIdFromIndexFindResult(findCommand->reply->getValue());
            REQUIRE(list2.empty());
        });
    };
}
