#include "exception.h"

namespace Core {

Exception::Exception(const QString& message)
    : std::runtime_error(std::string(message.toLocal8Bit()))
{
}

Exception::Exception(const Exception& e)
    : std::runtime_error(e.what())
{
}

TODOException::TODOException(const QString& uid)
    : Core::Exception(QString("%1 Not implemented").arg(uid))
{
}

}
