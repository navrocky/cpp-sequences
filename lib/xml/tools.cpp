#include "tools.h"

namespace XML {

QualifiedName XML::QualifiedName::parse(const String& qualifiedName)
{
    QualifiedName result;
    auto s = qualifiedName.toQString();
    auto i = s.indexOf(":");
    if (i >= 0) {
        result.prefix = s.left(i);
        result.name = s.mid(i + 1);
    } else {
        result.name = qualifiedName;
    }
    return result;
}

}
