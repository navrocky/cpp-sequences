#include "exception.h"

namespace Core {

Exception::Exception(const QString& message)
    : std::runtime_error(std::string(message.toLocal8Bit()))
{
}

}
