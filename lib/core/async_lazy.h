#pragma once

#include <functional>
#include <mutex>
#include <optional>

#include <lib/core/promise.h>

template <typename T>
class AsyncLazy {
public:
    using Getter = std::function<Promise<T>()>;

    AsyncLazy()
        : state(std::make_shared<State>())
    {
    }

    Promise<T> get(const Getter& getter) const
    {
        using namespace std;

        bool hasValue = false;
        {
            unique_lock<mutex> l(state->mutex);
            hasValue = state->value.has_value();
        }

        if (hasValue)
            return QtPromise::resolve(state->value.value());

        auto s = state;
        return getter().then([s](const T& v) {
            {
                unique_lock<mutex> l(s->mutex);
                s->value = v;
            }
            return QtPromise::resolve(v);
        });
    }

private:
    struct State {
        std::mutex mutex;
        std::optional<T> value;
    };
    std::shared_ptr<State> state;
};
