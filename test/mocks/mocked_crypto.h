#pragma once

#include <lib/crypto/key_containers.h>
#include <lib/crypto/provider.h>

class MockedCryptoProvider : public Crypto::Provider {
public:
    Crypto::DigestPtr getDigest() const override;
    Crypto::SignerPtr getSigner() const override;
    Crypto::CMSSignerPtr getCMSSigner() const override;
    Crypto::CertInfoFetcherNNPtr getCertInfoFetcher() const override;
    Crypto::KeyContainersPtr getKeyContainers() const override;
    void start() override;
};

class MockedKeyContainerProvider : public Crypto::KeyContainerProvider {
public:
    std::function<std::optional<Crypto::KeyContainer>(const QString& nameOrAliasOrId)> onProvide;

    std::optional<Crypto::KeyContainer> provide(const ContextPtr& ctx, const QString& nameOrAliasOrId) const override;
};
