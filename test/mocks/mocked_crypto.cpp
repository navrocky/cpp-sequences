#include "mocked_crypto.h"

#include <lib/core/exception.h>
#include <lib/crypto/key_containers.h>

class MockedKeyContainers : public Crypto::KeyContainers {
public:
    void validateFiles(const ContextPtr& ctx, Crypto::KeyContainerFiles& files) const override
    {
        // all fine
    }
};

Crypto::DigestPtr MockedCryptoProvider::getDigest() const { throw Core::TODOException("<548b2b2d>"); }

Crypto::SignerPtr MockedCryptoProvider::getSigner() const { throw Core::TODOException("<6cb5cc0e>"); }

Crypto::CMSSignerPtr MockedCryptoProvider::getCMSSigner() const { throw Core::TODOException("<dbc0ad72>"); }

Crypto::CertInfoFetcherPtr MockedCryptoProvider::getCertInfoFetcher() const { throw Core::TODOException("<f0cd80eb>"); }

Crypto::KeyContainersPtr MockedCryptoProvider::getKeyContainers() const
{
    return std::make_shared<MockedKeyContainers>();
}

nonstd::optional<Crypto::KeyContainer> MockedKeyContainerProvider::provide(
    const ContextPtr& ctx, const QString& nameOrAliasOrId) const
{
    return nonstd::nullopt;
}
