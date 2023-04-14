#pragma once

#include <memory>

namespace Log {

struct Message;
using MessagePtr = std::shared_ptr<Message>;

class Handler;
using HandlerPtr = std::shared_ptr<Handler>;

class Appender;
using AppenderPtr = std::shared_ptr<Appender>;

class MessageFormatter;
using MessageFormatterPtr = std::shared_ptr<MessageFormatter>;

}
