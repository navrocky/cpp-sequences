#pragma once

#include <QString>

namespace Core {

class ContentType {
public:
    static ContentType APPLICATION_JSON;

    ContentType(const QString& s);

    QString toString() const;

    bool operator==(ContentType const& other) const;
    bool operator!=(ContentType const& other) const;

private:
    QString s;
};

}
