#pragma once

#include <QString>

namespace XML {

class Signer {
public:
    virtual QByteArray sign(
        const QByteArray& xml, const QString& references, const QString& target)
        = 0;
};

}
