#pragma once

#include <vector>

#include <QString>

#include "message.h"

namespace Log {

struct TextBlock {
    QString text;
    Qt::GlobalColor color = Qt::color0;
};

class MessageFormatter {
public:
    virtual ~MessageFormatter() { }
    virtual std::vector<TextBlock> formatMessage(const Message& msg) = 0;
};

}
