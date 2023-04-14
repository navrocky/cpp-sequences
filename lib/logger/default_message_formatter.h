#pragma once

#include "lib/logger/message.h"
#include "message_formatter.h"

namespace Log {

class DefaultMessageFormatter : public MessageFormatter {
public:
    std::vector<TextBlock> formatMessage(const Message& msg) override;
};

}
