#pragma once

#include <lib/core/required_ptr.h>
#include <lib/crypto/key_containers.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/key_containers.h>

// Links crypto provider and key containers service together
class CryptoKeyContainerAdapter : public QObject,
                                  public Crypto::KeyContainerProvider,
                                  public KeyContainers::CryptoProvider {
    Q_OBJECT
public:
    struct Opts {
        DB::ConnectionNNPtr dbConnection;
        KeyContainers::KeyContainerFilesRepositoryNNPtr kcFilesRepo;
        Core::IdGeneratorNNPtr idGenerator;
        Audit::LogNNPtr auditLog;
    };
    CryptoKeyContainerAdapter(Opts&& opts);

    std::optional<Crypto::KeyContainer> provide(const ContextPtr& ctx, const QString& nameOrAliasOrId) const override;

    void validate(const ContextPtr& ctx, const Id& id, KeyContainers::NewKeyContainer& keyContainer) override;
    void validatePin(const ContextPtr& ctx, const Id& id, const QString& pin) override;

    void remove(const ContextPtr& ctx, const KeyContainers::KeyContainer& keyContainer) override;

    Crypto::ProviderPtr getCryptoProvider() const;
    void setCryptoProvider(const Crypto::ProviderPtr& newCryptoProvider);

    KeyContainers::KeyContainersServicePtr getKcService() const;
    void setKcService(const KeyContainers::KeyContainersServicePtr& newKcService);

private slots:
    void removableContainersChanged(const std::vector<Crypto::RemovableKeyContainer>& added,
        const std::vector<Crypto::RemovableKeyContainer>& removed);

private:
    Opts opts;
    Crypto::ProviderWeakPtr cryptoProvider;
    KeyContainers::KeyContainersServiceWeakPtr kcService;
};
