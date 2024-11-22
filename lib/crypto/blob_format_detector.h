#pragma once

#include <QByteArray>

namespace Crypto {

/// Определение формата файла по его содержимому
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
