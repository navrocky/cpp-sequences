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
    std::vector<QString> getRemovableFQCNs() override { return std::vector<QString>(); }

    void validatePin(const ContextPtr& ctx, const QString& name, const QString& pin) const override
    {
        // all fine
    }
};

Crypto::DigestPtr MockedCryptoProvider::getDigest() const { throw Core::TODOException("<548b2b2d>"); }

Crypto::SignerPtr MockedCryptoProvider::getSigner() const { throw Core::TODOException("<6cb5cc0e>"); }

Crypto::CMSSignerPtr MockedCryptoProvider::getCMSSigner() const { throw Core::TODOException("<dbc0ad72>"); }

Crypto::CertInfoFetcherNNPtr MockedCryptoProvider::getCertInfoFetcher() const
{
    throw Core::TODOException("<f0cd80eb>");
}

Crypto::KeyContainersPtr MockedCryptoProvider::getKeyContainers() const
{
    return std::make_shared<MockedKeyContainers>();
}

void MockedCryptoProvider::start() { }

std::optional<Crypto::KeyContainer> MockedKeyContainerProvider::provide(
    const ContextPtr& ctx, const QString& nameOrAliasOrId) const
{
    return onProvide ? onProvide(nameOrAliasOrId) : std::nullopt;
}
