#pragma once

#include <memory>
#include <vector>

#include <QString>

#include <lib/core/config.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

struct Key {
    Key(const Core::ConfigNode& config);

    QString store;
    QString name;
    QString alias;
    QString pin;
    QString type;
};

enum class CertStoreType {
    User,
    System
};

struct Cert {
    Cert(const Core::ConfigNode& config);

    QString name;
    QByteArray serial;
};

struct CertStore {
    CertStore(const Core::ConfigNode& config);

    CertStoreType type;
    QString name;
    std::vector<Cert> certs;

    const Cert* findCertByName(const QString& name) const;
};
using CertStorePtr = std::shared_ptr<CertStore>;

struct Config {
    Config(const Core::ConfigNode& config);

    QString keyStore;
    std::vector<Key> keys;
    CertStorePtr certStore;
    QString keyStoreDir;
    bool disableParallelQueries = false;
    bool useContextCache = true;
    int checkRemovableIntervalMsec;

    const Key* findKeyByName(const QString& name) const;
};

}
}
}
