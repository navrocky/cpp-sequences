#include "crypto_key_container_adapter.h"

#include <lib/core/exception.h>
#include <lib/crypto/provider.h>
#include <lib/db/connection.h>

CryptoKeyContainerAdapter::CryptoKeyContainerAdapter(Opts&& opts)
    : opts(std::move(opts))
{
}

std::optional<Crypto::KeyContainer> CryptoKeyContainerAdapter::provide(
    const ContextPtr& ctx, const QString& nameOrAliasOrId) const
{
    auto service = kcService.lock();
    auto list = service->findAll(
        ctx, KeyContainers::KeyContainersFilter { .idOrNameOrAlias = nameOrAliasOrId }, { .limit = 1 });
    auto kc = list >> firstOrNull();
    if (!kc)
        return std::nullopt;

    auto files = DB::runWithROTransaction(
        opts.dbConnection, [this, &kc](const auto& tx) { return opts.kcFilesRepo->findByContainerId(tx, kc->id); });

    return Crypto::KeyContainer {
        .id = kc->id,
        .name = kc->name,
        .group = kc->group,
        .pin = kc->pin,
        .files = files >> mapToVector([](const auto& f) {
            return Crypto::KeyContainer::File {
                .name = f.name,
                .body = f.body,
            };
        }),
    };
}

void CryptoKeyContainerAdapter::validate(
    const ContextPtr& ctx, const Id& id, KeyContainers::NewKeyContainer& keyContainer)
{
    Crypto::KeyContainer validatedContainer = {
        .id = id,
        .name = keyContainer.name,
        .group = keyContainer.group,
        .pin = keyContainer.pin,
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
    keyContainer.group = validatedContainer.group;
    keyContainer.pin = validatedContainer.pin;
    keyContainer.files = validatedContainer.files >> mapToVector([](const auto& f) {
        return KeyContainers::NewKeyContainerFile {
            .name = f.name,
            .body = f.body,
        };
    });
}

void CryptoKeyContainerAdapter::remove(const ContextPtr& ctx, const KeyContainers::KeyContainer& keyContainer)
{
    auto provider = cryptoProvider.lock();
    provider->getKeyContainers()->remove(ctx,
        Crypto::KeyContainer {
            .id = keyContainer.id,
            .name = keyContainer.name,
            .group = keyContainer.group,
        });
}
