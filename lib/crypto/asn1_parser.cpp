#include "asn1_parser.h"

#include <QTextCodec>

#include <lib/core/exception.h>

namespace Crypto {
namespace Asn1 {

DecoderException::DecoderException(const QString& message, const DecoderCtx& ctx)
    : Core::IllegalArgumentException(QString("%1, pos=%2").arg(message).arg(ctx.buf->pos() + ctx.startPos))
{
}

Node DerCoder::decode(const QByteArray& data)
{
    QByteArray dataCopy = data;
    QBuffer buf(&dataCopy);
    if (!buf.open(QIODevice::ReadOnly))
        throw Core::InternalErrorException("<4e05fb88>");
    return readNode(DecoderCtx { .buf = &buf, .startPos = 0 });
}

QByteArray DerCoder::encode(const Node& node)
{
    QBuffer buf;
    if (!buf.open(QIODevice::WriteOnly))
        throw Core::InternalErrorException("<ef469d50>");
    encodeNode(node, buf);
    return buf.buffer();
}

Node::Type DerCoder::readType(const DecoderCtx& ctx)
{
    char ch;
    auto l = ctx.buf->read(&ch, 1);
    if (l != 1)
        throw DecoderException("<f9e03df6> Cannot read type", ctx);
    Node::Type result;
    result.tag = TypeStandardTags(ch & 0b0001'1111);
    result.constructed = (ch & 0b0010'0000) != 0;
    result.clazz = TypeClass((ch & 0b1100'0000) >> 6);
    return result;
}

void reverseBytes(char* buf, int size) { std::reverse(buf, buf + size); }

uint32_t DerCoder::readLength(const DecoderCtx& ctx)
{
    char ch;
    if (ctx.buf->read(&ch, 1) != 1)
        return false;
    if ((ch & 0x80) == 0)
        // return short length
        return ch;

    // read long length
    int fieldSize = ch & 0x7F;
    if (fieldSize > 4)
        throw DecoderException(QString("<81cb7b48> Length of size %1 bytes is not supported").arg(fieldSize), ctx);

    uint32_t length = 0;
    if (ctx.buf->read((char*)&length, fieldSize) != fieldSize)
        throw DecoderException("<69726a8b> Cannot read length", ctx);

    reverseBytes((char*)&length, fieldSize);

    return length;
}

std::vector<Node> DerCoder::readSequence(uint32_t length, const DecoderCtx& ctx)
{
    std::vector<Node> result;
    while (length != 0) {
        auto before = ctx.buf->pos();
        auto node = readNode(ctx);
        auto readSize = ctx.buf->pos() - before;
        if (readSize > length)
            throw DecoderException("<39b8073a> Readed more than allowed length", ctx);
        length -= readSize;
        result.push_back(node);
    }
    return result;
}

Node DerCoder::readContainer(uint32_t length, const DecoderCtx& ctx)
{
    auto before = ctx.buf->pos();
    auto node = readNode(ctx);
    auto readSize = ctx.buf->pos() - before;
    if (readSize != length)
        throw DecoderException("<c1adc6e4> Read size is not expected", ctx);
    return node;
}

Node DerCoder::readNode(const DecoderCtx& ctx)
{
    Node result;
    result.type = readType(ctx);
    auto length = readLength(ctx);

    auto startPos = ctx.buf->pos();
    auto value = ctx.buf->read(length);
    if (value.size() != (int)length)
        throw DecoderException(QString("<1841b551> Cannot read value of size: %1").arg(length), ctx);

    switch (result.type.tag) {
        case TypeStandardTags::BOOLEAN:
        case TypeStandardTags::NULL_VALUE:
        case TypeStandardTags::OCTET_STRING:
        case TypeStandardTags::PRINTABLE_STRING:
        case TypeStandardTags::UTF8_STRING:
        case TypeStandardTags::IA5_STRING:
        case TypeStandardTags::BIT_STRING:
        case TypeStandardTags::INTEGER:
        case TypeStandardTags::OBJECT_IDENTIFIER:
        case TypeStandardTags::UTC_TIME:
            result.value = value;
            break;
        case TypeStandardTags::SET:
        case TypeStandardTags::CONTAINER:
        case TypeStandardTags::SEQUENCE: {
            if (!result.type.constructed)
                throw Core::InternalErrorException("<cc695e70> Container must be constructed");
            QBuffer seqBuf(&value);
            if (!seqBuf.open(QIODevice::ReadOnly))
                throw Core::InternalErrorException("<f77c7e12>");
            result.children = readSequence(length, { .buf = &seqBuf, .startPos = startPos });
            break;
        }
        default:
            throw DecoderException(
                QString("<d7dd124b> Unsupported tag: 0x%1").arg((int)result.type.tag, 2, 16, QLatin1Char('0')), ctx);
    }
    return result;
}

void DerCoder::encodeNode(const Node& node, QBuffer& buf)
{
    switch (node.type.tag) {
        case TypeStandardTags::SEQUENCE: {
            QBuffer childBuffer;
            if (!childBuffer.open(QIODevice::WriteOnly))
                throw Core::InternalErrorException("<6da2ae96>");
            for (const auto& child : node.children) {
                encodeNode(child, childBuffer);
            }
            write(node, childBuffer.buffer(), buf);
            break;
        }
        default:
            write(node, node.value, buf);
            break;
    }
}

void DerCoder::write(const Node& node, const QByteArray& value, QBuffer& buf)
{
    char type = (int)node.type.tag | node.type.constructed << 5 | (int)node.type.clazz << 6;
    if (buf.write(&type, 1) != 1)
        throw Core::InternalErrorException("<a41ad994>");
    auto size = value.size();
    if (value.size() < 128) {
        if (buf.write((char*)&size, 1) != 1)
            throw Core::InternalErrorException("<043ee676>");
    } else {
        int lengthSize = 0;
        auto sz = size;
        while (sz > 0) {
            sz = sz >> 8;
            lengthSize++;
        }
        if (buf.write((char*)&lengthSize, 1) != 1)
            throw Core::InternalErrorException("<ba7267e1>");
        if (buf.write((char*)&size, lengthSize) != lengthSize)
            throw Core::InternalErrorException("<3e57f780>");
    }
    if (buf.write(value) != value.size())
        throw Core::InternalErrorException("<89e878a8>");
}

auto getTextCodec(const char* name)
{
    auto codec = QTextCodec::codecForName(name);
    if (!codec)
        throw Core::InternalErrorException(QString("<fa155827> Codec not found: %1").arg(name));
    return codec;
}

static const char* CP1251_CODEC = "CP1251";

QString Node::toString() const
{
    switch (type.tag) {
        case TypeStandardTags::IA5_STRING:
            return getTextCodec(CP1251_CODEC)->toUnicode(value);
        case TypeStandardTags::UTF8_STRING:
        case TypeStandardTags::PRINTABLE_STRING:
            return QString::fromUtf8(value);
        default:
            throw Core::IllegalArgumentException("<442964da> Not a string");
    }
}

void Node::setIA5String(const QString& s)
{
    type.tag = TypeStandardTags::IA5_STRING;
    value = getTextCodec(CP1251_CODEC)->fromUnicode(s);
}

Node Node::asIA5String(const QString& s)
{
    Node result;
    result.setIA5String(s);
    return result;
}
}
}
