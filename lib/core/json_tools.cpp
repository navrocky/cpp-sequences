#include "json_tools.h"

#include "exception.h"

namespace Core {
namespace Json {

QJsonDocument parseDocument(const QByteArray& data)
{
    QJsonParseError error;
    auto result = QJsonDocument::fromJson(data, &error);
    if (result.isNull()) {
        throw JsonParsingException("<29bc9c9b>", data, error);
    }
    return result;
}

JsonParsingException::JsonParsingException(const QString& uid, const QByteArray& json, const QJsonParseError& error)
    : IllegalArgumentException(
          QString("%1 JSON parsing error: \"%2\". Offset: %3, Error place: %4")
              .arg(uid, error.errorString(), QString::number(error.offset), getErrorPlace(json, error.offset)))
{
}

QString JsonParsingException::getErrorPlace(const QByteArray& json, int offset)
{
    QString marker = "(here)";
    int contextSize = 20;
    auto str = QString::fromUtf8(json);
    str.insert(offset, marker);
    return str.mid(offset - contextSize, contextSize * 2 + marker.size()).trimmed();
}
}
}
