#pragma once

#include <QString>
#include <QVariant>

#include <lib/core/qvariant_walker.h>

#include "definitions.h"

namespace OpenId {

struct Configuration {
    QString issuer;
    QString authorizationEndpoint;
    QString tokenEndpoint;
    QString introspectionEndpoint;
    QString userInfoEndpoint;
    QString jwksUri;

    static ConfigurationNNPtr fromVariant(const QVariant& v);
};

struct Key {
    // The unique identifier for the key.
    QString kid;

    // The family of cryptographic algorithms used with the key.
    QString kty;

    // The specific cryptographic algorithm used with the key. This is an optional parameter
    QString alg;

    // How the key was meant to be used; sig represents the signature.
    QString use;

    // The modulus for the RSA public key.
    QString n;

    // The exponent for the RSA public key.
    QString e;

    // x.509 cert chain
    std::vector<QString> x5c;

    static KeyNNPtr fromWalker(const Core::QVariantWalker& v);
};

using Keys = std::vector<KeyNNPtr>;

}
