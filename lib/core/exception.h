#pragma once

#include <functional>
#include <set>

#include <QException>
#include <QString>

namespace Core {

class Exception : public QException {
public:
    Exception(const QString& type, const QString& message);

    QString getType() const { return type; }
    QString getUid() const { return uid; }
    QString getMessage() const { return messageWithoutUid; }

    const char* what() const noexcept override;
    void raise() const override;
    QException* clone() const override;

private:
    Exception();

    QString type;
    QString uid;
    std::string message;
    QString messageWithoutUid;
};

class TODOException : public Exception {
public:
    TODOException(const QString& uid);
};

class InternalErrorException : public Exception {
public:
    InternalErrorException(const QString& message);
};

class ArgumentRequiredException : public Exception {
public:
    ArgumentRequiredException(const QString& message);
};

class IllegalArgumentException : public Exception {
public:
    IllegalArgumentException(const QString& message);
};

class IllegalStateException : public Exception {
public:
    IllegalStateException(const QString& message);
};

class InvalidOperationException : public Exception {
public:
    InvalidOperationException(const QString& message);
};

class NotFoundException : public Exception {
public:
    NotFoundException(const QString& message);
};

class AlreadyExistsException : public Exception {
public:
    AlreadyExistsException(const QString& message);
};

class AuthorizationNeededException : public Exception {
public:
    AuthorizationNeededException(const QString& uid);
};

class ForbiddenException : public Exception {
public:
    ForbiddenException(const QString& message);
    ForbiddenException(const QString& uid, const std::set<QString>& requiredPermissions);
};

class TimeoutException : public Exception {
public:
    TimeoutException(const QString& message);
};

void iterateInnerExceptions(
    const std::exception& e, const std::function<void(const std::exception& e, int level)>& consumer);
QString exceptionToString(const std::exception& e, int padding = 2);

namespace StdError {
extern const QString InternalError;
extern const QString ArgumentRequired;
extern const QString IllegalArgument;
extern const QString InvalidOperation;
extern const QString NotFound;
extern const QString NotImplemented;
extern const QString Unauthorized;
extern const QString Forbidden;
extern const QString AlreadyExists;
extern const QString AuthorizationNeeded;
extern const QString IllegalState;
extern const QString Timeout;
}

}
