#pragma once

#include <vector>

#include <QString>

#include <lib/core/definitions.h>
#include <lib/core/optional.hpp>

#include "definitions.h"
#include "../../definitions.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class X509CertKeyRepository {
public:
    virtual ~X509CertKeyRepository();
    virtual X509CertificatePtr findCertByName(const ContextPtr& ctx, const QString& name) = 0;
    virtual PrivateKeyPtr findKeyByName(const ContextPtr& ctx, const QString& name) = 0;
    X509CertificatePtr getCertByName(const ContextPtr& ctx, const QString& name);
    PrivateKeyPtr getKeyByName(const ContextPtr& ctx, const QString& name);
};

class X509CertKeyProxyRepository : public X509CertKeyRepository {
public:
    X509CertKeyProxyRepository(const std::vector<X509CertKeyRepositoryPtr>& repos);

    X509CertificatePtr findCertByName(const ContextPtr& ctx, const QString& name) override;
    PrivateKeyPtr findKeyByName(const ContextPtr& ctx, const QString& name) override;

private:
    std::vector<X509CertKeyRepositoryPtr> repos;
};

class X509CertKeyFileRepository : public X509CertKeyRepository {
public:
    X509CertKeyFileRepository(const ConfigPtr& config);

    X509CertificatePtr findCertByName(const ContextPtr& ctx, const QString& name) override;
    PrivateKeyPtr findKeyByName(const ContextPtr& ctx, const QString& name) override;

private:
    ConfigPtr config;
};

class X509CertKeyContainersRepository : public X509CertKeyRepository {
public:
    X509CertKeyContainersRepository(const KeyContainerProviderPtr& provider);

    X509CertificatePtr findCertByName(const ContextPtr& ctx, const QString& name) override;
    PrivateKeyPtr findKeyByName(const ContextPtr& ctx, const QString& name) override;

private:
    nonstd::optional<QByteArray> readContainerFile(const ContextPtr& ctx,
                                                   const QString& name,
                                                   const QString& fileName);

    KeyContainerProviderPtr provider;
};

}
}
}
