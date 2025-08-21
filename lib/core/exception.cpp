#include "exception.h"

#include "std_tools.h"
#include <QGlobalStatic>
#include <QRegularExpression>

namespace Core {

namespace StdError {
const QString InternalError = "INTERNAL_ERROR";
const QString ArgumentRequired = "ARGUMENT_REQUIRED";
const QString IllegalArgument = "ILLEGAL_ARGUMENT";
const QString InvalidOperation = "INVALID_OPERATION";
const QString NotFound = "OBJECT_NOT_FOUND";
const QString NotImplemented = "NOT_IMPLEMENTED";
const QString Unauthorized = "UNAUTHORIZED";
const QString Forbidden = "FORBIDDEN";
const QString AlreadyExists = "ALREADY_EXISTS";
const QString AuthorizationNeeded = "AUTHORIZATION_NEEDED";
const QString IllegalState = "ILLEGAL_STATE";
const QString Timeout = "TIMEOUT";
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

InvalidOperationException::InvalidOperationException(const QString& message)
    : Exception(StdError::InvalidOperation, message)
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

AlreadyExistsException::AlreadyExistsException(const QString& message)
    : Exception(StdError::AlreadyExists, message)
{
}

AuthorizationNeededException::AuthorizationNeededException(const QString& uid)
    : Exception(StdError::AuthorizationNeeded, QString("%1 Authorization needed").arg(uid))
{
}

ForbiddenException::ForbiddenException(const QString& message)
    : Exception(StdError::Forbidden, message)
{
}

ForbiddenException::ForbiddenException(const QString& uid, const std::set<QString>& requiredPermissions)
    : Exception(StdError::Forbidden,
          QString("%1 Insufficient permissions: %2").arg(uid, requiredPermissions >> joinToString(", ")))
{
}

TimeoutException::TimeoutException(const QString& message)
    : Exception(StdError::Timeout, message)
{
}

IllegalStateException::IllegalStateException(const QString& message)
    : Exception(StdError::IllegalState, message)
{
}

QString exceptionToString(const std::exception& e, int padding)
{
    QStringList sl;
    iterateInnerExceptions(e, [&](const auto& e, int level) {
        QString prefix = level == 0 ? "" : "Caused by: ";
        sl << QString("%1%2%3").arg(QString(" ").repeated(padding * level), prefix, e.what());
    });
    return sl.join("\n");
}

void iterateInnerExceptionsImpl(
    const std::exception& e, int level, const std::function<void(const std::exception& e, int level)>& consumer)
{
    consumer(e, level);
    try {
        std::rethrow_if_nested(e);
    } catch (const std::exception& nestedException) {
        iterateInnerExceptionsImpl(nestedException, level + 1, consumer);
    } catch (...) {
    }
}

void iterateInnerExceptions(
    const std::exception& e, const std::function<void(const std::exception& e, int level)>& consumer)
{
    iterateInnerExceptionsImpl(e, 0, consumer);
}
}
