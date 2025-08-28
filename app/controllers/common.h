#pragma once

#include <lib/core/definitions.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>
#include <lib/two_factor/definitions.h>

/// Добавление хэш сумм данных в атрибуты аудита
void addDigestAuditAttrs(const ContextPtr& ctx, const Crypto::Data& digest);

/// Явное добавление имени контейнера в атрибуты аудита
void addKeyInfoAuditAttrs(const ContextPtr& ctx, const KeyContainers::KeyContainersServiceNNPtr& keyContainersService,
    const QString& certIdOrNameOrAlias);

/// Типичная проверка двухфакторной верификации для использования в контроллерах
void checkTwoFactor(const ContextPtr& ctx, const KeyContainers::KeyContainersServiceNNPtr& keyContainersService,
    const TwoFactor::ServicePtr& twoFactorService, const QString& operation, const QString& nameOrAliasOrId);
