#pragma once

#include <vector>

#include <QByteArray>

namespace Crypto {
namespace Asn1 {

enum class TypeClass {
    UNIVERSAL = 0b00,
    APPLICATION = 0b01,
    CONTEXT_SPECIFIC = 0b10,
    PRIVATE = 0b11
};

enum class TypeStandardTags {
    BOOLEAN = 1,
    INTEGER = 2,
    BIT_STRING = 3,
    OCTET_STRING = 4,
    NULL_VALUE = 5,
    OBJECT_IDENTIFIER = 6,
    UTF8_STRING = 12,
    SEQUENCE = 16,
    SET = 17,
    PRINTABLE_STRING = 19,
    UTC_TIME = 23,
};

struct Node {
    int tagClass;
    int tagConstructed;
    int tagNumber;
    QByteArray value;
    std::vector<Node> children;
};

class DerParser {
public:
    Node parse(const QByteArray& data);
};

}
}
