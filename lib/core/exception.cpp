#include "exception.h"

#include <QGlobalStatic>
#include <QRegularExpression>

namespace Core {

namespace StdError {
const QString InternalError = "INTERNAL_ERROR";
const QString ArgumentRequired = "ARGUMENT_REQUIRED";
const QString IllegalArgument = "ILLEGAL_ARGUMENT";
const QString NotFound = "OBJECT_NOT_FOUND";
const QString NotImplemented = "NOT_IMPLEMENTED";
const QString Unauthorized = "UNAUTHORIZED";
const QString Forbidden = "FORBIDDEN";
}

namespace {
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, rx, ("<([0-9a-f]+)>\\s*"));
}

Exception::Exception(const QString& type, const QString& message)
    : type(type)
{
    auto m = rx->match(message);
    this->message = message.toStdString();
    if (m.hasMatch()) {
        QString s = message;
        s.remove(m.capturedStart(0), m.capturedLength(0));
        messageWithoutUid = s.trimmed();
        uid = m.captured(1);
    } else {
        messageWithoutUid = message;
    }
}

const char* Exception::what() const noexcept { return message.c_str(); }

void Exception::raise() const { throw *this; }

QException* Exception::clone() const
{
    auto e = new Exception();
    e->uid = uid;
    e->type = type;
    e->message = message;
    e->messageWithoutUid = messageWithoutUid;
    return e;
}

Exception::Exception() { }

TODOException::TODOException(const QString& uid)
    : Exception(Core::StdError::NotImplemented, QString("%1 Not implemented").arg(uid))
{
}

InternalErrorException::InternalErrorException(const QString& message)
    : Exception(StdError::InternalError, message)
{
}

IllegalArgumentException::IllegalArgumentException(const QString& message)
    : Exception(StdError::IllegalArgument, message)
{
}

NotFoundException::NotFoundException(const QString& message)
    : Exception(StdError::NotFound, message)
{
}

ArgumentRequiredException::ArgumentRequiredException(const QString& message)
    : Exception(StdError::ArgumentRequired, message)
{
}

}
