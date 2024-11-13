#pragma once

#include <memory>
#include <mutex>
#include <thread>

#include <lib/core/size_limited_cache.h>

namespace Core {

template <typename Key, typename Value>
class ThreadCache {
public:
    using ValueFactory = typename Core::SizeLimitedCache<Key, Value>::ValueFactory;
    ThreadCache(int sizePerThread, int threadsNumber = 0)
        : threadCaches(threadsNumber != 0 ? threadsNumber : std::thread::hardware_concurrency() * 2,
              [this](auto id) { return createCacheForThread(id); })
        , sizePerThread(sizePerThread)
    {
    }

    const Value& get(const Key& key, const ValueFactory& valueFactory)
    {
        auto threadCache = getCacheForThread();

        auto id = std::this_thread::get_id();
        auto it = keysToReset.find(id);
        if (it != keysToReset.end()) {
            std::list<Key>& v = it->second;
            while (!v.empty()) {
                auto key = v.front();
                v.pop_front();
                threadCache->reset(key);
            }
        }

        // working with thread bounded cache without any locks
        return threadCache->get(key, valueFactory);
    }

    void reset(const Key& key)
    {
        auto threadCache = getCacheForThread();
        threadCache->reset(key);
    }

    void resetAll(const Key& key)
    {
        const std::lock_guard lock(threadCachesMutex);
        for (const auto& id : threadCaches.getKeys()) {
            keysToReset[id].push_back(key);
        }
    }

    int currentSize() const { return threadCaches.currentSize(); };

private:
    using ThreadId = std::thread::id;
    using Cache = Core::SizeLimitedCache<Key, Value>;
    using CachePtr = std::shared_ptr<Cache>;

    CachePtr createCacheForThread(ThreadId id)
    {
        return std::make_shared<Core::SizeLimitedCache<Key, Value>>(sizePerThread);
    }

    CachePtr getCacheForThread()
    {
        const std::lock_guard<std::mutex> lock(threadCachesMutex);
        auto id = std::this_thread::get_id();
        return threadCaches.get(id);
    }

    Core::SizeLimitedCache<ThreadId, CachePtr> threadCaches;
    int sizePerThread;
    std::mutex threadCachesMutex;
    std::map<ThreadId, std::list<Key>> keysToReset;
};

}
