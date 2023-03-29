#pragma once

#include <functional>
#include <utility>

template <typename Value> class Wrapper {
public:
    using Deleter = std::function<void(const Value&)>;

    Wrapper(const Value& value, Deleter&& deleter)
        : value(value)
        , deleter(std::move(deleter))
        , useDeleter(true)
    {
    }
    Wrapper(Wrapper&& w)
        : value(w.value)
        , deleter(std::move(w.deleter))
        , useDeleter(true)
    {
    }

    Wrapper(const Wrapper&) = delete;
    Value& operator=(const Value&) = delete;
    void operator=(const Wrapper&) = delete;

    Value take()
    {
        useDeleter = false;
        return value;
    }

    ~Wrapper()
    {
        if (useDeleter)
            deleter(value);
    }

    const Value& getValue() const { return value; }
    const Value& operator*() const { return value; }

private:
    Value value;
    Deleter deleter;
    bool useDeleter;
};

template <typename T> static Wrapper<T> wrap(const T& value, typename Wrapper<T>::Deleter&& deleter)
{
    return Wrapper<T>(value, std::move(deleter));
}
