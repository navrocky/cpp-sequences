#include "configuration.h"

using namespace Core;

namespace OpenId {

ConfigurationNNPtr Configuration::fromVariant(const QVariant& v)
{
    QVariantWalker w(v);
    auto res = makeNNShared<Configuration>();
    res->issuer = w["issuer"].required<QString>();
    res->authorizationEndpoint = w["authorization_endpoint"].required<QString>();
    res->tokenEndpoint = w["token_endpoint"].required<QString>();
    res->introspectionEndpoint = w["introspection_endpoint"].required<QString>();
    res->userInfoEndpoint = w["userinfo_endpoint"].required<QString>();
    res->jwksUri = w["jwks_uri"].required<QString>();
    return res;
}

KeyNNPtr Key::fromWalker(const Core::QVariantWalker& w)
{
    auto res = makeNNShared<Key>();
    res->kid = w["kid"].required<QString>();
    res->kty = w["kty"].required<QString>();
    res->alg = w["alg"].required<QString>();
    res->use = w["use"].required<QString>();
    res->n = w["n"].required<QString>();
    res->e = w["e"].required<QString>();
    res->x5c = w["x5c"].mapList([](const QVariantWalker& w) { return w.required<QString>(); });
    return res;
}

}
