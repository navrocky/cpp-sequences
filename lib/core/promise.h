#pragma once

#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>

template <typename T>
using Promise = QtPromise::QPromise<T>;

template <typename T, typename Err>
Promise<T> promiseReject(Err&& err)
{
    return Promise<void>([&](const auto& resolve, const auto& reject) { reject(std::forward(err)); });
}
