#pragma once

#include <QString>

namespace XML {

class Signer {
public:
    enum class Mode {
        Standard,
        Smev
    };

    virtual QByteArray sign(const QString& requestId, const QByteArray& xml, const QString& references,
        const QString& target, const QString& cert, Mode mode)
        = 0;
    virtual bool verify(const QString& requestId, const QByteArray& xml) = 0;
};

}
