#pragma once

#include <QString>

typedef unsigned char xmlChar;

namespace XML {

class String {
public:
    String(const char* data);
    String(const xmlChar* data, bool ownsData = false);
    String(const QString& data);
    String(const String&);
    ~String();

    operator const xmlChar*() const { return data; }

    QString toQString() const;

    size_t length() const;

private:
    const xmlChar* data;
    bool ownsData;
};

bool operator==(const String&, const String&);
bool operator==(const String&, const char*);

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
