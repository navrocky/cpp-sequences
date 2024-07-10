#include "crypto_key_container_adapter.h"

#include <lib/crypto/provider.h>
#include <lib/db/connection.h>

CryptoKeyContainerAdapter::CryptoKeyContainerAdapter(Opts&& opts)
    : opts(std::move(opts))
{
}

nonstd::optional<Crypto::KeyContainer> CryptoKeyContainerAdapter::provide(
    const ContextPtr& ctx, const QString& nameOrAliasOrId) const
{
    auto service = kcService.lock();
    auto list = service->findAll(
        ctx, KeyContainers::KeyContainersFilter { .idOrNameOrAlias = nameOrAliasOrId }, { .limit = 1 });
    auto kc = list >> firstOrNull();
    if (!kc)
        return nonstd::nullopt;

    auto files = DB::runWithROTransaction(
        opts.dbConnection, [this, &kc](const auto& tx) { return opts.kcFilesRepo->findByContainerId(tx, kc->id); });

    return Crypto::KeyContainer {
        .name = kc->name,
        .files = files >> mapToVector([](const auto& f) {
            return Crypto::KeyContainer::File {
                .name = f.name,
                .body = f.body,
            };
        }),
    };
}

void CryptoKeyContainerAdapter::validate(const ContextPtr& ctx, KeyContainers::NewKeyContainer& keyContainer)
{
    Crypto::KeyContainer validatedContainer = {
        .name = keyContainer.name,
        .files = keyContainer.files >> mapToVector([](const auto& f) {
            return Crypto::KeyContainer::File {
                .name = f.name,
                .body = f.body,
            };
        }),
    };

    auto provider = cryptoProvider.lock();
    provider->getKeyContainers()->validate(ctx, validatedContainer);

    keyContainer.name = validatedContainer.name;
    keyContainer.files = validatedContainer.files >> mapToVector([](const auto& f) {
        return KeyContainers::NewKeyContainerFile {
            .name = f.name,
            .body = f.body,
        };
    });
}
