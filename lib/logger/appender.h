#pragma once

#include <QString>

#include "message.h"

namespace Log {

class Appender {
public:
    virtual void append(const Message& msg) = 0;
};

}
