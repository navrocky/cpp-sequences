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

Config::Config(const ::Config::ConfigNode& config)
{
    keyStore = config["keyStore"].getRequired<QString>();
    const auto& keysList = config["keys"].reqList();
    for (const auto& it : keysList) {
        keys.push_back(Key(it));
    }
    auto cs = config["certStore"];
    if (!cs.isNull())
        certStore = std::make_shared<CertStore>(cs);
    keyStoreDir = config["keyStoreDir"].getOrDefault<QString>();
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
    disableParallelQueries = config["disableParallelQueries"].getOrDefault(false);
    useContextCache = config["useContextCache"].getOrDefault(false);
    checkRemovableIntervalMsec = config["checkRemovableIntervalMsec"].getOrDefault(0);
#ifdef USE_CRYPTOPRO_DSS
    auto dssSlaveConfig = config["dssSlave"];
    dssSlaveBinaryPath = dssSlaveConfig["binaryPath"].getOrDefault<QString>();
    dssSlaveLogLevel = dssSlaveConfig["logLevel"].getOrDefault<QString>("INFO");
#endif
    validateCertChain = config["validateCertChain"].getOrDefault(false);
    checkCertValidity = config["checkCertValidity"].getOrDefault(true);
    checkCertKeyUsage = config["checkCertKeyUsage"].getOrDefault(false);
    checkLicenseIntervalSec = config["checkLicenseIntervalSec"].getOrDefault(43200);
}

const Key* Config::findKeyByName(const QString& name) const
{
    auto it
        = std::find_if(keys.begin(), keys.end(), [&name](const auto& c) { return c.alias == name || c.name == name; });
    return it != keys.end() ? &*it : nullptr;
}

Key::Key(const ::Config::ConfigNode& config)
{
    store = config["keyStore"].getOrDefault<QString>();
    name = config["name"].getRequired<QString>();
    alias = config["alias"].getOrDefault<QString>();
    pin = config["pin"].getOrDefault<QString>();
    type = config["type"].getOrDefault<QString>();
}

CertStoreType strToType(const QString& s)
{
    if (s == "user")
        return CertStoreType::User;
    if (s == "system")
        return CertStoreType::System;
    throw Core::IllegalArgumentException(QString("<4af05ab8> Unknown store type: %1").arg(s));
}

CertStore::CertStore(const ::Config::ConfigNode& config)
    : type(strToType(config["type"].getRequired<QString>()))
    , name(config["name"].getRequired<QString>())
{
    const auto& certsConfig = config["certs"].reqList();
    for (const auto& c : certsConfig) {
        certs.push_back(Cert(c));
    }
}

const Cert* CertStore::findCertByName(const QString& name) const
{
    auto it = std::find_if(certs.begin(), certs.end(), [&name](const auto& c) { return c.name == name; });
    return it != certs.end() ? &*it : nullptr;
}

Cert::Cert(const ::Config::ConfigNode& config)
    : name(config["name"].getRequired<QString>())
    , serial(QByteArray::fromHex(config["serial"].getRequired<QString>().toUtf8()))
{
}

}
}
}
