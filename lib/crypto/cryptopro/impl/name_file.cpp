#include "name_file.h"

#include <lib/core/exception.h>
#include <lib/crypto/asn1_parser.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

NameFile::NameFile(const QByteArray& data)
    : data(data)
{
}

QString NameFile::getName() const
{
    auto node = Asn1::DerCoder::decode(data);
    if (node.children.size() != 1)
        throw Core::IllegalArgumentException("<6defb260>");
    auto textNode = node.children[0];
    return textNode.toString();
}

void NameFile::setName(const QString& name)
{
    auto node = Asn1::DerCoder::decode(data);
    if (node.children.size() != 1)
        throw Core::IllegalArgumentException("<ddf338f3>");
    auto& textNode = node.children[0];
    if (textNode.type.tag != Asn1::TypeStandardTags::IA5_STRING)
        throw Core::IllegalArgumentException("<409290bc>");
    textNode.value = name.toUtf8();
    data = Asn1::DerCoder::encode(node);
}

}
}
}
