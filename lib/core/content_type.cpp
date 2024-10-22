#include "content_type.h"

#include <QStringList>

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

namespace Core {

ContentType ContentType::APPLICATION_JSON("application/json");
ContentType ContentType::APPLICATION_JSON_UTF8("application/json; charset=utf-8");
ContentType ContentType::MULTIPART_FORM_DATA("multipart/form-data");

class InvalidContentTypeException : public Core::IllegalArgumentException {
public:
    InvalidContentTypeException(const QString& uid, const QString& contentType)
        : Core::IllegalArgumentException(QString("%1 Invalid content type: %2").arg(uid, contentType))
    {
    }
};

ContentType::ContentType(const QString& s)
{
    auto l = s.split(";");
    if (l.isEmpty())
        throw InvalidContentTypeException("<1e3a1896>", s);
    auto splittedContentType = l[0].split("/");
    if (splittedContentType.size() != 2)
        throw InvalidContentTypeException("<65f92b46>", s);
    type = splittedContentType[0].trimmed().toLower();
    subType = splittedContentType[1].trimmed().toLower();
    l.removeAt(0);
    parseDirectives(s, l);
}

QString ContentType::toString() const
{
    QStringList sl;
    sl.push_back(QString("%1/%2").arg(type, subType));
    for (const auto& p : directives) {
        sl.push_back(QString("%1=%2").arg(p.first, p.second));
    }
    return sl.join("; ");
}

bool ContentType::operator==(const ContentType& other) const { return type == other.type && subType == other.subType; }

bool ContentType::operator!=(const ContentType& other) const { return !(*this == other); }

void ContentType::parseDirectives(const QString& contentType, const QStringList& sl)
{
    for (const auto& p : sl) {
        auto pair = p.split("=");
        if (pair.size() != 2)
            throw InvalidContentTypeException("<e3908ba4>", contentType);
        directives[pair[0].trimmed().toLower()] = pair[1].trimmed();
    }
}
}
