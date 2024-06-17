#pragma once

#include <QByteArray>

namespace Crypto {

class BlobFormatDetector {
public:
    enum class Format {
        UNKNOWN,
        ZIP,
        PEM,
        DER,
    };

    static Format detect(const QByteArray& data);
};

}
