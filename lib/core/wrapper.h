#pragma once

#include <functional>
#include <memory>
#include <utility>

/// Данный класс обёртка позволяет вызвать код по автоматическому освобождению ресурса при выходе из зоны видимости и
/// отсутствию дополнительных ссылок
template <typename T>
class Wrapper {
public:
    using Deleter = std::function<void(T&)>;

    Wrapper() { }
    Wrapper(const T& v, Deleter&& deleter)
        : d(std::shared_ptr<Holder>(new Holder { v, std::move(deleter) }, [](Holder* h) {
            if (h->deleter)
                h->deleter(h->value);
            delete h;
        }))
    {
    }

    const T& operator*() const { return d->value; }

    const T* operator->() const { return &d->value; }

    bool isNotEmpty() const { return d.get() != nullptr; }
    bool isEmpty() const { return !isNotEmpty(); }

private:
    struct Holder {
        T value;
        Deleter deleter;
    };
    std::shared_ptr<Holder> d;
};

template <typename T>
static Wrapper<T> wrap(const T& value, typename Wrapper<T>::Deleter&& deleter)
{
    return Wrapper<T>(value, std::move(deleter));
}
