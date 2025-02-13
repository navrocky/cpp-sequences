#pragma once

#include <functional>
#include <map>
#include <vector>

#include "exception.h"

namespace Core {

template <typename Key, typename Value>
class SizeLimitedCache {
public:
    using ValueFactory = std::function<Value(Key)>;

    SizeLimitedCache(int size, const ValueFactory& factory = ValueFactory())
        : size(size)
        , factory(factory)
    {
    }

    const Value& get(const Key& key, const ValueFactory& factory = ValueFactory())
    {
        auto it = values.find(key);
        if (it != values.end()) {
            touchKey(key);
            return it->second;
        }

        Value v;
        if (factory) {
            v = factory(key);
        } else if (this->factory) {
            v = this->factory(key);
        } else {
            throw Core::InternalErrorException("<1fe6fa59> Factory not provided");
        }

        values[key] = v;
        touchKey(key);
        return values[key];
    }

    void reset(const Key& key)
    {
        auto it = std::find(accesses.begin(), accesses.end(), key);
        if (it != accesses.end()) {
            accesses.erase(it);
        }
        values.erase(key);
    }

    int currentSize() const { return values.size(); }
    std::vector<Key> getKeys() const
    {
        std::vector<Key> res;
        res.reserve(values.size());
        for (const auto& p : values) {
            res.push_back(p.first);
        }
        return res;
    }

private:
    void touchKey(const Key& key)
    {
        auto it = std::find(accesses.begin(), accesses.end(), key);

        // already latest
        if (it == accesses.begin() && !accesses.empty())
            return;

        // move to head
        if (it != accesses.end()) {
            accesses.erase(it);
        }
        accesses.insert(accesses.begin(), key);

        while (accesses.size() > size && accesses.size() > 0) {
            auto back = accesses.end() - 1;
            values.erase(*back);
            accesses.erase(back);
        }
    }

    size_t size;
    std::vector<Key> accesses;
    std::map<Key, Value> values;
    ValueFactory factory;
};
}
