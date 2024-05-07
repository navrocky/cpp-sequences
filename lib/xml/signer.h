#pragma once

#include <QString>

namespace XML {

class Signer {
public:
    enum class Algorithm {
        XMLDSig,
        XMLDSigSmev
    };

    virtual ~Signer() { }

    virtual QByteArray sign(const QString& requestId, const QByteArray& xml, const QString& references,
        const QString& target, const QString& cert, Algorithm algorithm)
        = 0;
    virtual bool verify(const QString& requestId, const QByteArray& xml) = 0;
};

}
