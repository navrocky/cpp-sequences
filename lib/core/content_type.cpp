#include "content_type.h"
namespace Core {

ContentType ContentType::APPLICATION_JSON("application/json");

ContentType::ContentType(const QString& s)
    : s(s)
{
}

QString ContentType::toString() const { return s; }

bool ContentType::operator==(const ContentType& other) const { return s.compare(other.s, Qt::CaseInsensitive) == 0; }

bool ContentType::operator!=(const ContentType& other) const { return !(*this == other); }

}
