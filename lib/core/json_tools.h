#pragma once

#include <QJsonDocument>

#include "exception.h"

namespace Core {
namespace Json {

class JsonParsingException : public IllegalArgumentException {
public:
    JsonParsingException(const QString& uid, const QByteArray& json, const QJsonParseError& error);

private:
    QString getErrorPlace(const QByteArray& json, int offset);
};

QJsonDocument parseDocument(const QByteArray& data);

}
}
