#include "blob_format_detector.h"

#include <QDataStream>
#include <QRegularExpression>

namespace Crypto {

bool isZip(const QByteArray& data)
{
    QDataStream s(data);
    quint32 header;
    if (s.readRawData((char*)&header, sizeof(header)) != sizeof(header))
        return false;
    return header == 0x04034b50;
}

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, PEM_START_RX, ("-----BEGIN (.+)-----"))

bool isPem(const QByteArray& data)
{
    auto s = QString::fromUtf8(data);
    auto m = PEM_START_RX->match(s);
    return m.hasMatch();
}

bool isDer(const QByteArray& data)
{
    // check for ASN.1 DER format

    QDataStream s(data);
    char type;

    int pos = 0;

    auto read = [&s, &pos](char* data, int size) {
        auto ok = s.readRawData(data, size) == size;
        pos += size;
        return ok;
    };

    // read type
    if (!read(&type, 1))
        return false;

    // check for SEQUENCE + CONSTRUCTED
    if (type != 0x30)
        return false;

    // read first size byte
    char b;
    if (!read(&b, 1))
        return false;

    int size = 0;
    if ((b & 0x80) > 0) {
        // size >127 bytes, calc size of size field from byte and read real size
        int sizeOfSizeField = b & 0x7F;
        // read real size
        for (int i = 0; i < sizeOfSizeField; i++) {
            if (!read(&b, 1))
                return false;
            size = size << 8 | b;
        }
    } else {
        // size <= 127. Use already readed byte as size
        size = b;
    }

    return pos + size == data.size();
}

BlobFormatDetector::Format BlobFormatDetector::detect(const QByteArray& data)
{
    if (isZip(data))
        return Format::ZIP;
    if (isDer(data))
        return Format::DER;
    if (isPem(data))
        return Format::PEM;
    return Format::UNKNOWN;
}

}
