#pragma once

#include <memory>

#include <lib/3rdparty/not-null/not_null.hpp>

template <typename T>
using NullablePtr = std::shared_ptr<T>;

template <typename T>
using NotNullPtr = cpp::not_null<NullablePtr<T>>;

template <typename T, typename... Args>
inline NotNullPtr<T> makeNNShared(Args&&... args)
{
    return cpp::assume_not_null(std::make_shared<T>(std::forward<Args>(args)...));
}

template <typename T, typename... Args>
inline NullablePtr<T> makeShared(Args&&... args)
{
    return std::make_shared<T>(std::forward<Args>(args)...);
}
