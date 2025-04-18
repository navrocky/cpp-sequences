#pragma once

#include <lib/crypto/key_containers.h>
#include <lib/crypto/provider.h>

class MockedCryptoProvider : public Crypto::Provider {
public:
    Crypto::DigestNNPtr getDigest() const override;
    Crypto::SignerNNPtr getSigner() const override;
    Crypto::CMSSignerNNPtr getCMSSigner() const override;
    Crypto::CertInfoFetcherNNPtr getCertInfoFetcher() const override;
    Crypto::KeyContainersNNPtr getKeyContainers() const override;
    Crypto::RemovableKeyContainersNNPtr getRemovableKeyContainers() const override;
    Crypto::CpDssNNPtr getCpDss() const override;
    void start() override;
};

class MockedKeyContainerProvider : public Crypto::KeyContainerProvider {
public:
    std::function<std::optional<Crypto::KeyContainer>(const QString& nameOrAliasOrId)> onProvide;

    std::optional<Crypto::KeyContainer> provide(const ContextPtr& ctx, const QString& nameOrAliasOrId) const override;
};
