// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <condition_variable>
#include <mutex>

#include <QString>

#include <lib/core/http_tools.h>
#include <lib/core/size_limited_cache.h>
#include <lib/core/std_tools.h>
#include <lib/core/thread_cache.h>
#include <lib/core/types.h>
#include <lib/cp_dss/certificates_service.h>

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

TEST_CASE("Thread cache", "[tools]")
{
    Core::ThreadCache<QString, Value> threadCache(2, 2);

    auto valueFactory = [](const auto& key) { return Value { .key = key, .threadId = this_thread::get_id() }; };

    mutex m1;
    std::condition_variable resumeThread1;
    mutex m2;
    std::condition_variable resumeThread2;
    std::atomic_bool resumeThread2Triggered = false;

    thread::id threadId1;
    thread::id threadId2;

    thread thread1([&]() {
        // put two values to cache
        auto v1 = threadCache.get("1", valueFactory);
        REQUIRE(v1.key == "1");
        threadId1 = v1.threadId;

        // resume thread 2
        resumeThread2.notify_one();
        resumeThread2Triggered = true;

        // wait for thread2 finished
        {
            unique_lock l(m1);
            resumeThread1.wait(l);
        }

        auto v2 = threadCache.get("1", valueFactory);
        REQUIRE(v2.key == "1");
        REQUIRE(v1.threadId == v2.threadId);
    });

    thread thread2([&]() {
        // wait for signal for resuming
        if (!resumeThread2Triggered) {
            unique_lock l(m2);
            resumeThread2.wait(l);
        }
        auto v = threadCache.get("1", valueFactory);
        REQUIRE(v.key == "1");
        REQUIRE(v.threadId != threadId1);
        threadId2 = v.threadId;

        // resume thread 1
        resumeThread1.notify_one();
    });

    thread1.join();
    thread2.join();

    REQUIRE(threadId1 != threadId2);
}

TEST_CASE("Convert route to RX", "[tools]")
{
    REQUIRE(
        Core::convertRouteToRx("/keys/{id}").toStdString() == QString("^\\/keys\\/(?<id>[^/]+)\\/?$").toStdString());
    REQUIRE(Core::convertRouteToRx("/keys/**").toStdString() == QString("^\\/keys\\/.*$").toStdString());
    REQUIRE(Core::convertRouteToRx("/keys/{id}/values/**").toStdString()
            == QString("^\\/keys\\/(?<id>[^/]+)\\/values\\/.*$").toStdString());
    REQUIRE(Core::convertRouteToRx("/").toStdString() == QString("^\\/$").toStdString());
    REQUIRE(
        Core::convertRouteToRx("/v2/calc_digest").toStdString() == QString("^\\/v2\\/calc_digest\\/?$").toStdString());
}
