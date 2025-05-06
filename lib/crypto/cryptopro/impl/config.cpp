#include "config.h"

#include <QProcess>

#include <lib/core/exception.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

using namespace Core;

QString execShellCmd(const QString& cmd)
{
    QProcess proc;
    proc.start("whoami", QStringList());
    if (!proc.waitForFinished()) {
        proc.kill();
        throw Core::InternalErrorException("<69cd6ff1> Cannot execute whoami command");
    }
    auto output = proc.readAllStandardOutput();
    return QString::fromLocal8Bit(output).trimmed();
}

Config::Config(const ConfigNode& config)
{
    keyStore = config["keyStore"].reqStr();
    const auto& keysList = config["keys"].reqList();
    for (const auto& it : keysList) {
        keys.push_back(Key(it));
    }
    auto cs = config["certStore"];
    if (!cs.isNull())
        certStore = std::make_shared<CertStore>(cs);
    keyStoreDir = config["keyStoreDir"].optStr();
    if (keyStoreDir.isEmpty()) {
        QString name = qgetenv("USER");
        if (name.isEmpty())
            name = qgetenv("USERNAME");
        if (name.isEmpty())
            name = execShellCmd("whoami");
        if (name.isEmpty())
            throw Core::InternalErrorException("<da27615e> Cannot detect current username");
        keyStoreDir = QString("/var/opt/cprocsp/keys/%1").arg(name);
    }
    disableParallelQueries = config["disableParallelQueries"].optBool(false);
    useContextCache = config["useContextCache"].optBool(false);
    checkRemovableIntervalMsec = config["checkRemovableIntervalMsec"].optInt(0);
    validateCertChain = config["validateCertChain"].optBool(false);
    checkCertKeyUsage = config["checkCertKeyUsage"].optBool(false);
}

const Key* Config::findKeyByName(const QString& name) const
{
    auto it
        = std::find_if(keys.begin(), keys.end(), [&name](const auto& c) { return c.alias == name || c.name == name; });
    return it != keys.end() ? &*it : nullptr;
}

Key::Key(const ConfigNode& config)
{
    store = config["keyStore"].optStr();
    name = config["name"].reqStr();
    alias = config["alias"].optStr();
    pin = config["pin"].optStr();
    type = config["type"].optStr();
}

CertStoreType strToType(const QString& s)
{
    if (s == "user")
        return CertStoreType::User;
    if (s == "system")
        return CertStoreType::System;
    throw Core::IllegalArgumentException(QString("<4af05ab8> Unknown store type: %1").arg(s));
}

CertStore::CertStore(const ConfigNode& config)
    : type(strToType(config["type"].reqStr()))
    , name(config["name"].reqStr())
{
    for (const auto& c : config["certs"].reqList()) {
        certs.push_back(Cert(c));
    }
}

const Cert* CertStore::findCertByName(const QString& name) const
{
    auto it = std::find_if(certs.begin(), certs.end(), [&name](const auto& c) { return c.name == name; });
    return it != certs.end() ? &*it : nullptr;
}

Cert::Cert(const ConfigNode& config)
    : name(config["name"].reqStr())
    , serial(QByteArray::fromHex(config["serial"].reqStr().toUtf8()))
{
}

}
}
}
