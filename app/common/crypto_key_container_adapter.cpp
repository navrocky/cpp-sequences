#include "crypto_key_container_adapter.h"

#include <lib/audit/action_descriptor.h>
#include <lib/audit/common_attrs.h>
#include <lib/core/exception.h>
#include <lib/core/logger.h>
#include <lib/crypto/provider.h>
#include <lib/db/connection.h>
#include <lib/key_containers/key_containers.h>

using namespace std;

CLASS_LOGGER(CryptoKeyContainerAdapter)

namespace {
AUDIT_DEFINE_ACTION(KEY_CONTAINER_INSERTED, "Вставлен ключевой носитель")
AUDIT_DEFINE_ACTION(KEY_CONTAINER_REMOVED, "Извлечён ключевой носитель")
}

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

    std::vector<KeyContainers::KeyContainerFile> files;

    switch (kc->type) {
        case KeyContainers::KeyType::PERSISTENT:
            files = DB::runWithROTransaction(opts.dbConnection,
                [this, &kc, &ctx](const auto& tx) { return opts.kcFilesRepo->findByContainerId(ctx, tx, kc->id); });
            break;
        case KeyContainers::KeyType::REMOVABLE:
            break;
    }

    return Crypto::KeyContainer {
        .id = kc->id,
        .removable = kc->type == KeyContainers::KeyType::REMOVABLE,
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

inline OptQString strToOpt(const QString& s) { return s.isEmpty() ? nullopt : optional(s); }

void CryptoKeyContainerAdapter::validate(
    const ContextPtr& ctx, const Id& id, KeyContainers::NewKeyContainer& keyContainer)
{
    Crypto::KeyContainer validatedContainer = {
        .id = id,
        .name = keyContainer.name.value_or(QString()),
        .group = keyContainer.group.value_or(QString()),
        .pin = keyContainer.pin.value_or(QString()),
        .files = keyContainer.files >> mapToVector([](const auto& f) {
            return Crypto::KeyContainer::File {
                .name = f.name,
                .body = f.body,
            };
        }),
    };

    auto provider = cryptoProvider.lock();
    provider->getKeyContainers()->validate(ctx, validatedContainer);

    keyContainer.name = strToOpt(validatedContainer.name);
    keyContainer.group = strToOpt(validatedContainer.group);
    keyContainer.pin = strToOpt(validatedContainer.pin);
    keyContainer.files = validatedContainer.files >> mapToVector([](const auto& f) {
        return KeyContainers::NewKeyContainerFile {
            .name = f.name,
            .body = f.body,
        };
    });
}

void CryptoKeyContainerAdapter::validatePin(const ContextPtr& ctx, const Id& id, const QString& pin)
{
    auto provider = cryptoProvider.lock();
    auto kcs = kcService.lock();
    auto kc = kcs->findById(ctx, id);
    if (!kc)
        throw Core::NotFoundException(QString("<d40dd5dc> Container not found by id: %1").arg(id));
    provider->getKeyContainers()->validatePin(ctx, kc->name, pin);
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

Crypto::ProviderPtr CryptoKeyContainerAdapter::getCryptoProvider() const { return cryptoProvider.lock(); }

void CryptoKeyContainerAdapter::setCryptoProvider(const Crypto::ProviderPtr& newCryptoProvider)
{
    cryptoProvider = newCryptoProvider;

    if (newCryptoProvider) {
        connect(newCryptoProvider->getRemovableKeyContainers().get(), &Crypto::RemovableKeyContainers::listChanged,
            this, &CryptoKeyContainerAdapter::removableContainersChanged);
    }
}

KeyContainers::KeyContainersServicePtr CryptoKeyContainerAdapter::getKcService() const { return kcService.lock(); }

void CryptoKeyContainerAdapter::setKcService(const KeyContainers::KeyContainersServicePtr& newKcService)
{
    kcService = newKcService;
}

void CryptoKeyContainerAdapter::removableContainersChanged(
    const std::vector<Crypto::RemovableKeyContainer>& added, const std::vector<Crypto::RemovableKeyContainer>& removed)
{
    auto ctx = make_shared<Context>();
    try {
        auto kcs = kcService.lock();
        if (!kcs)
            throw Core::InternalErrorException("<ca7c29ed>");

        ctx->requestId = Core::RequestId::generate();
        ctx->internalCall = true;

        for (const auto& rkc : added) {
            auto kc = kcs->findAll(ctx, { .name = rkc.name }, { .limit = 1 }) >> firstOrNull();
            Id id;
            if (!kc) {
                id = kcs->addRemovable(ctx,
                    {
                        .name = rkc.name,
                    });
            } else {
                // TODO: Необходимо обновить имя контейнера, если оно изменилось
                id = kc->id;
            }
            opts.auditLog->logAction(ctx, KEY_CONTAINER_INSERTED_DESCR,
                {
                    AUDIT_ATTR(Audit::CommonAttrs::CERT_NAME_ATTR, rkc.name),
                    AUDIT_ATTR(Audit::CommonAttrs::CERT_ID_ATTR, id),
                });
        }

        for (const auto& rkc : removed) {
            auto kc = kcs->findAll(ctx, { .name = rkc.name }, { .limit = 1 }) >> firstOrNull();
            auto id = kc ? kc->id : Id();
            opts.auditLog->logAction(ctx, KEY_CONTAINER_REMOVED_DESCR,
                {
                    AUDIT_ATTR(Audit::CommonAttrs::CERT_NAME_ATTR, rkc.name),
                    AUDIT_ATTR(Audit::CommonAttrs::CERT_ID_ATTR, id),
                });
        }

    } catch (const std::exception& e) {
        qCCritical(log).noquote() << ctx << "<c85ae988> Error during processing removable key containers list change"
                                  << Core::exceptionToString(e);
    }
}
