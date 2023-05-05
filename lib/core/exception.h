#pragma once

#include <stdexcept>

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

class NotFoundException : public Exception {
public:
    NotFoundException(const QString& message);
};

namespace StdError {
extern const QString InternalError;
extern const QString ArgumentRequired;
extern const QString IllegalArgument;
extern const QString NotFound;
extern const QString NotImplemented;
extern const QString Unauthorized;
extern const QString Forbidden;
}

}
