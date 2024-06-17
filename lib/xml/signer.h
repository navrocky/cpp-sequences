#pragma once

#include <QString>

#include <lib/core/definitions.h>

namespace XML {

class Signer {
public:
    enum class Algorithm {
        XMLDSig,
        XMLDSigSmev
    };

    virtual ~Signer() { }

    virtual QByteArray sign(const ContextPtr& ctx, const QByteArray& xml, const QString& references,
        const QString& target, const QString& cert, Algorithm algorithm)
        = 0;
    virtual bool verify(const ContextPtr& ctx, const QByteArray& xml) = 0;
};

}
