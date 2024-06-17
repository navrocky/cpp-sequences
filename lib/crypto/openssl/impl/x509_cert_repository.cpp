#include "x509_cert_repository.h"

#include <lib/core/exception.h>

#include "../../key_containers.h"
#include "private_key.h"
#include "x509_certificate.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

X509CertKeyRepository::~X509CertKeyRepository() { }

X509CertificatePtr X509CertKeyRepository::getCertByName(const ContextPtr& ctx, const QString& name)
{
    auto cert = findCertByName(ctx, name);
    if (!cert)
        throw Core::NotFoundException(QString("<6a69b96d> Certificate not found by name: %1").arg(name));
    return cert;
}

PrivateKeyPtr X509CertKeyRepository::getKeyByName(const ContextPtr& ctx, const QString& name)
{
    auto key = findKeyByName(ctx, name);
    if (!key)
        throw Core::NotFoundException(QString("<74d91674> Private key not found by name: %1").arg(name));
    return key;
}

X509CertKeyProxyRepository::X509CertKeyProxyRepository(const std::vector<X509CertKeyRepositoryPtr>& repos)
    : repos(repos)
{
}

X509CertificatePtr X509CertKeyProxyRepository::findCertByName(const ContextPtr& ctx, const QString& name)
{
    for (const auto& repo : repos) {
        auto cert = repo->findCertByName(ctx, name);
        if (cert)
            return cert;
    }
    return X509CertificatePtr();
}

PrivateKeyPtr X509CertKeyProxyRepository::findKeyByName(const ContextPtr& ctx, const QString& name)
{
    for (const auto& repo : repos) {
        auto key = repo->findKeyByName(ctx, name);
        if (key)
            return key;
    }
    return PrivateKeyPtr();
}

X509CertKeyFileRepository::X509CertKeyFileRepository(const ConfigPtr& config)
    : config(config)
{
}

X509CertificatePtr X509CertKeyFileRepository::findCertByName(const ContextPtr& ctx, const QString& name)
{
    auto data = X509Certificate::tryReadPEMDataByName(config, name);
    if (!data)
        return X509CertificatePtr();
    return X509Certificate::readPEM(*data, name);
}

PrivateKeyPtr X509CertKeyFileRepository::findKeyByName(const ContextPtr& ctx, const QString& name)
{
    return PrivateKey::tryReadByName(config, name);
}

X509CertKeyContainersRepository::X509CertKeyContainersRepository(const KeyContainerProviderPtr& provider)
    : provider(provider)
{
}

nonstd::optional<QByteArray> X509CertKeyContainersRepository::readContainerFile(
    const ContextPtr& ctx, const QString& name, const QString& fileName)
{
    auto kc = provider->provide(ctx, name);
    if (!kc)
        return nonstd::nullopt;
    const auto& files = kc->files;
    auto it = std::find_if(files.begin(), files.end(), [&fileName](const auto& f) { return f.name == fileName; });
    if (it == files.end())
        throw Core::NotFoundException(
            QString("<fcab6a8b> File \"%1\" not found in key container: %1").arg(fileName, name));
    return it->body;
}

X509CertificatePtr X509CertKeyContainersRepository::findCertByName(const ContextPtr& ctx, const QString& name)
{
    auto body = readContainerFile(ctx, name, "cert.pem");
    if (!body)
        return X509CertificatePtr();
    return X509Certificate::readPEM(*body, name);
}

PrivateKeyPtr X509CertKeyContainersRepository::findKeyByName(const ContextPtr& ctx, const QString& name)
{
    auto body = readContainerFile(ctx, name, "key.pem");
    if (!body)
        return PrivateKeyPtr();
    return PrivateKey::readPEM(*body, name);
}

}
}
}
