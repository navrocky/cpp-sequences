#pragma once

#include <memory>
#include <vector>

#include <QString>

#include <lib/core/config.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

struct Key {
    Key(const Core::Config& config);

    QString name;
    QString alias;
    QString pin;
};

enum class CertStoreType {
    User,
    System
};

struct Cert {
    Cert(const Core::Config& config);

    QString name;
    QByteArray serial;
};

struct CertStore {
    CertStore(const Core::Config& config);

    CertStoreType type;
    QString name;
    std::vector<Cert> certs;

    const Cert* findCertByName(const QString& name) const;
};
using CertStorePtr = std::shared_ptr<CertStore>;

struct Config {
    Config(const Core::Config& config);

    QString keyStore;
    std::vector<Key> keys;
    CertStorePtr certStore;

    const Key* findKeyByName(const QString& name) const;
};
using ConfigPtr = std::shared_ptr<const Config>;

}
}
}
