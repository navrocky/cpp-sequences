#pragma once

#include <lib/core/required_ptr.h>
#include <lib/crypto/key_containers.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/key_containers.h>

// Links crypto provider and key containers service together
class CryptoKeyContainerAdapter : public Crypto::KeyContainerProvider,
                                  public KeyContainers::CryptoProvider {
public:
    struct Opts {
        RequiredPtr<DB::Connection> dbConnection;
        RequiredPtr<KeyContainers::KeyContainerFilesRepository> kcFilesRepo;
    };
    CryptoKeyContainerAdapter(Opts&& opts);

    std::weak_ptr<KeyContainers::KeyContainersService> kcService;
    std::weak_ptr<const Crypto::Provider> cryptoProvider;

    std::optional<Crypto::KeyContainer> provide(
        const ContextPtr& ctx, const QString& nameOrAliasOrId) const override;

    void validate(const ContextPtr& ctx, const Id& id, KeyContainers::NewKeyContainer& keyContainer) override;
    void remove(const ContextPtr& ctx, const KeyContainers::KeyContainer& keyContainer) override;

private:
    Opts opts;
};
