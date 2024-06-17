#include "private_key.h"

#include <openssl/pem.h>

#include <QDir>
#include <QFileInfo>

#include <lib/core/finalize.h>

#include "openssl_exception.h"
#include "tools.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

PrivateKey::PrivateKey(EVP_PKEY* key)
    : key(key)
{
}

PrivateKey::~PrivateKey() { EVP_PKEY_free(key); }

PrivateKeyPtr PrivateKey::readPEM(const QByteArray& data, const QString& name)
{
    auto bio = bioFromData(data);
    auto pkey = PEM_read_bio_PrivateKey(*bio, nullptr, nullptr, nullptr);
    if (!pkey)
        throw OpenSSLException(QString("<c2f08ea3> Reading private key failed: %1").arg(name));
    return std::make_shared<PrivateKey>(pkey);
}

PrivateKeyPtr PrivateKey::tryReadByName(const ConfigPtr& config, const QString& name)
{
    auto keyPath = QDir(QDir(config->keysDir).absoluteFilePath(name)).absoluteFilePath("key.pem");

    if (!QFileInfo::exists(keyPath))
        return PrivateKeyPtr();

    QFile f(keyPath);
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException(QString("<e1f82fcf> Cannot read private key: %1").arg(keyPath));

    return readPEM(f.readAll(), name);
}

bool PrivateKey::isPEMKey(const QByteArray& data)
{
    auto bio = bioFromData(data);
    auto pkey = PEM_read_bio_PrivateKey(*bio, nullptr, nullptr, nullptr);
    if (!pkey)
        return false;
    EVP_PKEY_free(pkey);
    return true;
}

}
}
}
