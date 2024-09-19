#include "configuration.h"

namespace OpenId {

ConfigurationPtr Configuration::fromVariant(const QVariant& v)
{
    Core::QVariantWalker w(v);
    auto res = std::make_shared<Configuration>();
    res->issuer = w["issuer"].asString();
    res->authorizationEndpoint = w["authorization_endpoint"].asString();
    res->tokenEndpoint = w["token_endpoint"].asString();
    res->introspectionEndpoint = w["introspection_endpoint"].asString();
    res->userInfoEndpoint = w["userinfo_endpoint"].asString();
    res->jwksUri = w["jwks_uri"].asString();
    return res;
}

KeyPtr Key::fromWalker(const Core::QVariantWalker& w)
{
    auto res = std::make_shared<Key>();
    res->kid = w["kid"].asString();
    res->kty = w["kty"].asString();
    res->alg = w["alg"].asString();
    res->use = w["use"].asString();
    res->n = w["n"].asString();
    res->e = w["e"].asString();
    res->x5c = w["x5c"].mapList<QString>([](const auto& w) { return w.asString(); });
    return res;
}

}
