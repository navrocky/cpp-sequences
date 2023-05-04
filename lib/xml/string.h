#pragma once

#include <QString>

typedef unsigned char xmlChar;

namespace XML {

class String {
public:
    String();
    String(const char* data);
    String(const xmlChar* data, bool ownsData = false);
    String(const QString& data);
    String(const String&);
    String(String&&);
    String(const QByteArray& data);
    ~String();

    operator const xmlChar*() const { return data; }

    QString toQString() const;
    QByteArray toQByteArray() const;

    size_t length() const;

    bool isNull() const { return data == nullptr; }

    void operator=(String&&);
    void operator=(const String&);

    bool operator<(const String& other) const;

private:
    void initFromByteArray(const QByteArray& data);
    void copyFrom(const String& other);
    void moveFrom(String&& other);

    const xmlChar* data;
    bool ownsData;
};

bool operator==(const String&, const String&);
bool operator==(const String&, const char*);
bool operator!=(const String&, const String&);
bool operator!=(const String&, const char*);

}

namespace std {

template <>
struct hash<XML::String> {
    std::size_t operator()(XML::String const& s) const noexcept
    {
        auto length = s.length();
        std::size_t result = 0;
        const xmlChar* ch = s;
        for (auto i = 0ul; i < length; i++) {
            result = result * 31 + std::hash<unsigned char> {}(*ch);
            ch++;
        }
        return result;
    }
};

}
