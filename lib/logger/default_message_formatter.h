#pragma once

#include "message_formatter.h"

namespace Log {

class DefaultMessageFormatter : public MessageFormatter {
public:
    std::vector<TextBlock> formatMessage(QtMsgType, const QMessageLogContext&, const QString&) override;
};

}
