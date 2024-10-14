#pragma once

#include <map>

#include <QString>

namespace Core {

class ContentType {
public:
    static ContentType APPLICATION_JSON;
    static ContentType APPLICATION_JSON_UTF8;
    static ContentType MULTIPART_FORM_DATA;

    ContentType(const QString& s);

    QString toString() const;
    operator QString() const { return toString(); }

    bool operator==(ContentType const& other) const;
    bool operator!=(ContentType const& other) const;

    const std::map<QString, QString>& getDirectives() const { return directives; }

private:
    void parseDirectives(const QString& contentType, const QStringList& sl);

    QString type;
    QString subType;
    std::map<QString, QString> directives;
};

}
