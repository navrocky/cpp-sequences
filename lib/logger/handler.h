#pragma once

#include "definitions.h"

#include <QtDebug>

namespace Log {

struct HandlerImpl;

class Handler {
public:
    Handler();
    ~Handler();

    void addAppender(const AppenderPtr& appender);

    void setLogLevel(QtMsgType level);

private:
    HandlerImpl* d;
};

}
