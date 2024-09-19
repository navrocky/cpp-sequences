#pragma once

#include <optional>

#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>

template <typename T>
T await(const QtPromise::QPromise<T>& promise, int timeout = 10000)
{
    std::optional<T> result;
    std::string errorMessage;

    QEventLoop loop;

    promise.timeout(timeout)
        .then([&loop, &result](const T& value) {
            result = value;
            loop.exit();
        })
        .fail([&loop, &errorMessage](const QtPromise::QPromiseTimeoutException& e) {
            errorMessage = "<7a1a2a0a> Promise waiting timeout";
            loop.exit();
        })
        .fail([&loop, &errorMessage](const std::exception& e) {
            errorMessage = e.what();
            loop.exit();
        });

    loop.exec();

    if (!errorMessage.empty())
        throw std::runtime_error(errorMessage);

    return result.value();
}
