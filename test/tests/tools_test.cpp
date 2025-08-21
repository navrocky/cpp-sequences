// clazy:excludeall=non-pod-global-static

#include <condition_variable>
#include <mutex>

#include <QCoreApplication>
#include <QString>
#include <QTimer>

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/core/http_tools.h>
#include <lib/core/promise.h>
#include <lib/core/size_limited_cache.h>
#include <lib/core/std_tools.h>
#include <lib/core/thread_cache.h>
#include <lib/core/types.h>

using namespace std;

TEST_CASE("std::set tools", "[tools]")
{
    std::set<int> s = { 1, 2, 3 };

    REQUIRE(s >> contains(1));
    REQUIRE(s >> contains(1, 2));
    REQUIRE(!(s >> contains(4)));
}

TEST_CASE("Cache test", "[tools]")
{
    int i = 0;
    Core::SizeLimitedCache<QString, QString> cache(
        3, [&](const auto& key) { return QString("value_%1_%2").arg(key).arg(i++); });

    SECTION("Displacement")
    {
        REQUIRE(cache.get("1").toStdString() == "value_1_0");
        REQUIRE(cache.currentSize() == 1);
        REQUIRE(cache.get("1").toStdString() == "value_1_0");
        REQUIRE(cache.currentSize() == 1);
        REQUIRE(cache.get("2").toStdString() == "value_2_1");
        REQUIRE(cache.currentSize() == 2);
        REQUIRE(cache.get("3").toStdString() == "value_3_2");
        REQUIRE(cache.currentSize() == 3);
        REQUIRE(cache.get("4").toStdString() == "value_4_3");
        REQUIRE(cache.currentSize() == 3);
        REQUIRE(cache.get("3").toStdString() == "value_3_2");
        REQUIRE(cache.currentSize() == 3);
        REQUIRE(cache.get("1").toStdString() == "value_1_4");
        REQUIRE(cache.currentSize() == 3);
    }
    SECTION("Custom value factory")
    {
        REQUIRE(cache.get("5", [](const auto& k) { return k; }).toStdString() == "5");
        REQUIRE(cache.get("5", [](const auto& k) { return "discarded because 5 is cached"; }).toStdString() == "5");
    }
}

struct Value {
    QString key;
    thread::id threadId;
};

enum class ThreadState {
    THREAD1_STEP1,
    THREAD1_STEP2,
    THREAD2_STEP1,
    FINISH,
};

TEST_CASE("Thread cache", "[tools]")
{
    for (int i = 0; i < 1; i++) {
        Core::ThreadCache<QString, Value> threadCache(2, 2);

        auto valueFactory = [](const auto& key) { return Value { .key = key, .threadId = this_thread::get_id() }; };

        mutex m;
        std::condition_variable cv;
        ThreadState state = ThreadState::THREAD1_STEP1;

        thread::id threadId1;
        thread::id threadId2;

        auto setState = [&state, &cv](ThreadState newState) {
            if (state == newState)
                return;
            state = newState;
            cv.notify_one();
        };

        thread thread1([&]() {
            Value v1;
            while (state != ThreadState::FINISH) {
                unique_lock l(m);
                switch (state) {
                    case ThreadState::THREAD1_STEP1: {
                        // put two values to cache
                        v1 = threadCache.get("1", valueFactory);
                        REQUIRE(v1.key == "1");
                        threadId1 = v1.threadId;
                        setState(ThreadState::THREAD2_STEP1);
                        break;
                    }
                    case ThreadState::THREAD1_STEP2: {
                        auto v2 = threadCache.get("1", valueFactory);
                        REQUIRE(v2.key == "1");
                        REQUIRE(v1.threadId == v2.threadId);
                        setState(ThreadState::FINISH);
                        break;
                    }
                    case ThreadState::FINISH: {
                        break;
                    }
                    default: {
                        cv.wait(l);
                        break;
                    }
                }
            }
        });

        thread thread2([&]() {
            Value v1;
            while (state != ThreadState::FINISH) {
                unique_lock l(m);
                switch (state) {
                    case ThreadState::THREAD2_STEP1: {
                        auto v = threadCache.get("1", valueFactory);
                        REQUIRE(v.key == "1");
                        REQUIRE(v.threadId != threadId1);
                        threadId2 = v.threadId;
                        state = ThreadState::THREAD1_STEP2;
                        cv.notify_one();
                        break;
                    }
                    case ThreadState::FINISH: {
                        break;
                    }
                    default: {
                        cv.wait(l);
                        break;
                    }
                }
            }
        });

        thread1.join();
        thread2.join();

        REQUIRE(threadId1 != threadId2);
    }
}

TEST_CASE("Convert route to RX", "[tools]")
{
    REQUIRE(
        Core::convertRouteToRx("/keys/{id}").toStdString() == QString("^\\/keys\\/(?<id>[^\\/]+)\\/?$").toStdString());
    REQUIRE(Core::convertRouteToRx("/keys/**").toStdString() == QString("^\\/keys\\/.*$").toStdString());
    REQUIRE(Core::convertRouteToRx("/keys/{id}/values/**").toStdString()
        == QString("^\\/keys\\/(?<id>[^\\/]+)\\/values\\/.*$").toStdString());
    REQUIRE(Core::convertRouteToRx("/").toStdString() == QString("^\\/$").toStdString());
    REQUIRE(
        Core::convertRouteToRx("/v2/calc_digest").toStdString() == QString("^\\/v2\\/calc_digest\\/?$").toStdString());
}

TEST_CASE("Promise while", "[tools]")
{
    int argc = 0;
    QCoreApplication app(argc, nullptr);
    QEventLoop loop;

    int counter = 0;
    auto p = promiseWhile<bool>([&] {
        counter++;
        return counter < 10 ? promiseWhileContinue<bool>() : promiseWhileReturn(true);
    }).then([&] { loop.exit(); });

    loop.exec();

    REQUIRE(counter == 10);
}
