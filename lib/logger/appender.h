#pragma once

#include <QString>

namespace Log {

class Appender {
public:
    virtual void append(QtMsgType, const QMessageLogContext&, const QString&) = 0;
};

}
