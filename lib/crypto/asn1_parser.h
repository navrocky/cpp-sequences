#pragma once

#include <vector>

#include <QBuffer>
#include <QByteArray>

#include <lib/core/exception.h>

// Introduction to ASN1: https://letsencrypt.org/docs/a-warm-welcome-to-asn1-and-der/

namespace Crypto {
namespace Asn1 {

struct DecoderCtx {
    QBuffer* buf;
    qint64 startPos;
};

class DecoderException : public Core::IllegalArgumentException {
public:
    DecoderException(const QString& message, const DecoderCtx& ctx);
};

enum class TypeClass {
    UNIVERSAL = 0b00,
    APPLICATION = 0b01,
    CONTEXT_SPECIFIC = 0b10,
    PRIVATE = 0b11
};

enum class TypeStandardTags {
    CONTAINER = 0x00,
    BOOLEAN = 0x01,
    INTEGER = 0x02,
    BIT_STRING = 0x03,
    OCTET_STRING = 0x04,
    NULL_VALUE = 0x05,
    OBJECT_IDENTIFIER = 0x06,
    UTF8_STRING = 0x0C,
    PRINTABLE_STRING = 0x13,
    IA5_STRING = 0x16,
    UTC_TIME = 0x17,
    SEQUENCE = 0x10,
    SET = 0x11,
};

struct Node {
    struct Type {
        TypeStandardTags tag = TypeStandardTags::BOOLEAN;
        TypeClass clazz = TypeClass::UNIVERSAL;
        bool constructed = false;
    };

    Type type;
    QByteArray value;
    std::vector<Node> children;

    QString toString() const;
    void setIA5String(const QString& s);
    static Node asIA5String(const QString& s);
};

class DerCoder {
public:
    static Node decode(const QByteArray& data);
    static QByteArray encode(const Node& node);

private:
    static Node::Type readType(const DecoderCtx& ctx);
    static uint32_t readLength(const DecoderCtx& ctx);
    static std::vector<Node> readSequence(uint32_t length, const DecoderCtx& ctx);
    static Node readContainer(uint32_t length, const DecoderCtx& ctx);
    static Node readNode(const DecoderCtx& buf);
    static void encodeNode(const Node& node, QBuffer& buf);
    static void write(const Node& node, const QByteArray& value, QBuffer& buf);
};

}
}
