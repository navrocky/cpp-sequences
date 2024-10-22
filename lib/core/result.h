#pragma once

#include <variant>

#include "exception.h"

struct Success { };

template <typename SuccessType = Success, typename ErrorType = Core::Exception>
class Result {
public:
    Result(SuccessType&& v)
        : v(std::move(v))
    {
    }

    Result(ErrorType&& v)
        : v(std::move(v))
    {
    }

    bool isSucceess() const { return std::holds_alternative<SuccessType>(v); }

    SuccessType value() const { return std::get<SuccessType>(v); }
    ErrorType error() const { return std::get<ErrorType>(v); }

private:
    std::variant<SuccessType, ErrorType> v;
};
