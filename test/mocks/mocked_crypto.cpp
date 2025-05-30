#include "mocked_crypto.h"

#include <lib/core/exception.h>
#include <lib/crypto/key_containers.h>

class MockedKeyContainers : public Crypto::KeyContainers {
public:
    void validate(const ContextPtr& ctx, Crypto::KeyContainer& keyContainer) const override
    {
        // all fine
    }
    void remove(const ContextPtr& ctx, const Crypto::KeyContainer& keyContainer) const override
    {
        // nothing to do
    }
    // std::vector<QString> getRemovableFQCNs() override { return std::vector<QString>(); }

    void validatePin(const ContextPtr& ctx, const QString& name, const QString& pin) const override
    {
        // all fine
    }
};

Crypto::DigestNNPtr MockedCryptoProvider::getDigest() const { throw Core::TODOException("<548b2b2d>"); }

Crypto::SignerNNPtr MockedCryptoProvider::getSigner() const { throw Core::TODOException("<6cb5cc0e>"); }

Crypto::CMSSignerNNPtr MockedCryptoProvider::getCMSSigner() const { throw Core::TODOException("<dbc0ad72>"); }

Crypto::CertInfoFetcherNNPtr MockedCryptoProvider::getCertInfoFetcher() const
{
    throw Core::TODOException("<f0cd80eb>");
}

Crypto::KeyContainersNNPtr MockedCryptoProvider::getKeyContainers() const
{
    return makeNNShared<MockedKeyContainers>();
}

Crypto::RemovableKeyContainersNNPtr MockedCryptoProvider::getRemovableKeyContainers() const
{
    throw Core::TODOException("<890520b4>");
}

#ifdef USE_CRYPTOPRO_DSS
Crypto::CpDssNNPtr MockedCryptoProvider::getCpDss() const { throw Core::TODOException("<352822f6>"); }
#endif

void MockedCryptoProvider::start() { }

std::optional<Crypto::KeyContainer> MockedKeyContainerProvider::provide(
    const ContextPtr& ctx, const QString& nameOrAliasOrId) const
{
    return onProvide ? onProvide(nameOrAliasOrId) : std::nullopt;
}
