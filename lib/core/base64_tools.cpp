#include "base64_tools.h"

#include "exception.h"

namespace Core {
namespace Base64 {

QByteArray operator>>(const QByteArray& base64, const DecodeProps& props)
{
    auto result
        = QByteArray::fromBase64Encoding(base64, props.opts | QByteArray::Base64Option::AbortOnBase64DecodingErrors);
    if (!result)
        throw Core::IllegalArgumentException("<c8521643> Invalid base64");
    return result.decoded;
}

}
}
