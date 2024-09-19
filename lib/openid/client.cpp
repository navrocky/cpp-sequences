#include "client.h"

#include <lib/core/qvariant_walker.h>

namespace OpenId {

Client::~Client() { }

Configuration Configuration::fromVariant(const QVariant& v)
{
    Core::QVariantWalker w(v);
    return Configuration {
        .issuer = w["issuer"].asString(),
        .jwksUri = w["jwks_uri"].asString(),
    };
}

Key Key::fromWalker(const Core::QVariantWalker& w)
{
    return Key {
        .kid = w["kid"].asString(),
        .kty = w["kty"].asString(),
        .alg = w["alg"].asString(),
        .use = w["use"].asString(),
        .n = w["n"].asString(),
        .e = w["e"].asString(),
        .x5c = w["x5c"].mapList<QString>([](const auto& w) { return w.asString(); }),
    };
}
}
