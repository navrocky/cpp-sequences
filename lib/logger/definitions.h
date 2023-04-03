#pragma once

#include <memory>

namespace Log {

class Handler;
using HandlerPtr = std::shared_ptr<Handler>;

class Appender;
using AppenderPtr = std::shared_ptr<Appender>;

class MessageFormatter;
using MessageFormatterPtr = std::shared_ptr<MessageFormatter>;

}
