#pragma once

#include <QString>

namespace Core {
namespace Base64 {

struct BaseOpts {
    QByteArray::Base64Options opts;
};

struct EncodeToByteArrayProps : public BaseOpts { };
inline EncodeToByteArrayProps encodeToByteArray(QByteArray::Base64Options opts = QByteArray::Base64Options())
{
    return { opts };
}

struct EncodeToStringProps : public BaseOpts { };
inline EncodeToStringProps encodeToString(QByteArray::Base64Options opts = QByteArray::Base64Options())
{
    return { opts };
}
inline QString operator>>(const QByteArray& data, const EncodeToStringProps& props)
{
    return data.toBase64(props.opts);
}

struct DecodeProps : public BaseOpts { };
inline DecodeProps decode(QByteArray::Base64Options opts = QByteArray::Base64Options()) { return { opts }; }

// inline QByteArray operator>>(const QString& base64, const DecodeProps& props)
// {
//     return base64.toUtf8() >> decode(props.opts);
// }

QByteArray operator>>(const QByteArray& base64, const DecodeProps& props);

}
}
