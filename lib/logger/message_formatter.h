#pragma once

#include <vector>

#include <QString>

namespace Log {

struct TextBlock {
    QString text;
    Qt::GlobalColor color = Qt::color0;
};

class MessageFormatter {
public:
    virtual std::vector<TextBlock> formatMessage(QtMsgType, const QMessageLogContext&, const QString&) = 0;
};

}
