#pragma once

#include <stdexcept>

#include <QString>

namespace Core {

class Exception : public std::runtime_error {
public:
    Exception(const QString& message);
};

}
