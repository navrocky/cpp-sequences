#include "config.h"

#include <lib/core/exception.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

using namespace Core;

Config::Config(const Core::Config& config)
{
    keyStore = requireString(config, "keystore");
    for (const auto& it : config["keys"].toList()) {
        keys.push_back(Key(it.toMap()));
    }
    auto cs = config["certStore"];
    if (!cs.isNull()) {
        certStore = std::make_shared<CertStore>(cs.toMap());
    }
}

const Key* Config::findKeyByName(const QString& name) const
{
    auto it = std::find_if(keys.begin(), keys.end(), [&name](const auto& c) { return c.name == name; });
    return it != keys.end() ? &*it : nullptr;
}

Key::Key(const Core::Config& config)
{
    name = requireString(config, "name");
    alias = optionalString(config, "alias");
    pin = optionalString(config, "pin");
}

CertStoreType strToType(const QString& s)
{
    if (s == "user")
        return CertStoreType::User;
    if (s == "system")
        return CertStoreType::System;
    throw Core::IllegalArgumentException(QString("<4af05ab8> Unknown store type: %1").arg(s));
}

CertStore::CertStore(const Core::Config& config)
    : type(strToType(requireString(config, "type")))
    , name(requireString(config, "name"))
{
    for (const auto& c : config["certs"].toList()) {
        auto o = c.toMap();
        certs.push_back(Cert(o));
    }
}

const Cert* CertStore::findCertByName(const QString& name) const
{
    auto it = std::find_if(certs.begin(), certs.end(), [&name](const auto& c) { return c.name == name; });
    return it != certs.end() ? &*it : nullptr;
}

QByteArray hexToBin(const QString& s, bool reverse)
{
    auto ba = QByteArray::fromHex(s.toUtf8());
    if (reverse)
        std::reverse(ba.begin(), ba.end());
    return ba;
}

Cert::Cert(const Core::Config& config)
    : name(requireString(config, "name"))
    , serial(hexToBin(requireString(config, "serial"), true))
{
}

}
}
}
