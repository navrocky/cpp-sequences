#include "string.h"

#include <libxml/globals.h>
#include <string.h>

namespace XML {

String::String()
    : data(nullptr)
    , ownsData(false)
{
}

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

String::String(const QString& data) { initFromByteArray(data.toUtf8()); }

String::String(const QByteArray& data) { initFromByteArray(data); }

String::String(const String& other) { copyFrom(other); }

String::String(String&& s) { moveFrom(std::move(s)); }

String::~String()
{
    if (ownsData && data)
        xmlFree((void*)data);
}

QString String::toQString() const { return QString::fromUtf8(reinterpret_cast<const char*>(data)); }

QByteArray String::toQByteArray() const { return QByteArray((const char*)data); }

size_t String::length() const { return strlen(reinterpret_cast<const char*>(data)); }

void String::operator=(String&& other) { moveFrom(std::move(other)); }

bool String::operator<(const String& other) const { return strcmp((const char*)data, (const char*)other.data) < 0; }

void String::operator=(const String& other) { copyFrom(other); }

void String::initFromByteArray(const QByteArray& data)
{
    ownsData = true;
    auto size = data.size() + 1;
    xmlChar* copy = reinterpret_cast<xmlChar*>(xmlMalloc(size));
    strncpy(reinterpret_cast<char*>(copy), data.data(), size);
    this->data = copy;
}

void String::copyFrom(const String& other)
{
    ownsData = other.ownsData;
    if (ownsData) {
        auto size = other.length() + 1;
        xmlChar* copy = reinterpret_cast<xmlChar*>(xmlMalloc(size));
        strncpy(reinterpret_cast<char*>(copy), reinterpret_cast<const char*>(other.data), size);
        data = copy;
    } else {
        data = other.data;
    }
}

void String::moveFrom(String&& other)
{
    data = other.data;
    ownsData = other.ownsData;
    other.data = nullptr;
    other.ownsData = false;
}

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

bool operator!=(const String& a, const String& b) { return !(a == b); }

bool operator!=(const String& a, const char* b) { return !(a == b); }

}
