#pragma once

#include <QString>

namespace Log {

struct Message {
    QtMsgType level;
    const QMessageLogContext& ctx;
    QString msg;
    uint64_t threadNumber;
};

}
