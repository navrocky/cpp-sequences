#pragma once

#include <optional>

#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>

template <typename T>
using Promise = QtPromise::QPromise<T>;

template <typename T, typename Err>
Promise<T> promiseReject(Err&& err)
{
    return Promise<void>([&](const auto& resolve, const auto& reject) { reject(std::forward(err)); });
}

template <typename T>
using PromiseBuilder = std::function<Promise<std::optional<T>>()>;

/// Повторяет промис в бесконечном цикле. Выход производится по возврату пустого std::optional
template <typename T>
Promise<T> promiseWhile(const PromiseBuilder<T>& promiseBuilder)
{
    return promiseBuilder().then([promiseBuilder](const std::optional<T>& res) {
        if (res) {
            return QtPromise::resolve(*res);
        } else {
            return promiseWhile(promiseBuilder);
        }
    });
}

/// Хелпер для продолжения цикла
template <typename T>
Promise<std::optional<T>> promiseWhileContinue()
{
    return QtPromise::resolve(std::optional<T>());
}

/// Хелпер для возврата значения из цикла
template <typename T>
Promise<std::optional<T>> promiseWhileReturn(const T& value)
{
    return QtPromise::resolve(std::optional<T>(value));
}
