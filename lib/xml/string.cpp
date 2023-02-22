#include "string.h"

#include <libxml/globals.h>
#include <string.h>

namespace XML {

String::String(const char* data)
    : data(reinterpret_cast<const xmlChar*>(data))
    , ownsData(false)
{
}

String::String(const xmlChar* data, bool ownsData)
    : data(data)
    , ownsData(ownsData)
{
}

String::String(const QString& data)
    : ownsData(true)
{
    auto utf8 = data.toUtf8();
    auto size = utf8.size() + 1;
    xmlChar* copy = reinterpret_cast<xmlChar*>(xmlMalloc(size));
    strncpy(reinterpret_cast<char*>(copy), utf8.data(), size);
    this->data = copy;
}

String::String(const String& other)
    : ownsData(other.ownsData)
{
    if (ownsData) {
        auto size = other.length() + 1;
        xmlChar* copy = reinterpret_cast<xmlChar*>(xmlMalloc(size));
        strncpy(reinterpret_cast<char*>(copy), reinterpret_cast<const char*>(other.data), size);
        data = copy;
    } else {
        data = other.data;
    }
}

String::~String()
{
    if (ownsData)
        xmlFree((void*)data);
}

QString String::toQString() const { return QString::fromUtf8(reinterpret_cast<const char*>(data)); }

size_t String::length() const { return strlen(reinterpret_cast<const char*>(data)); }

bool operator==(const String& a, const String& b)
{
    auto ac = static_cast<const xmlChar*>(a);
    auto bc = static_cast<const xmlChar*>(b);
    if (ac == bc)
        return true;
    if (!ac || !bc)
        return false;
    return strcmp(reinterpret_cast<const char*>(ac), reinterpret_cast<const char*>(bc)) == 0;
}

bool operator==(const String& a, const char* b) { return a == String(b); }

}
