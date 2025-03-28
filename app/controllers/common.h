#pragma once

#include <lib/core/definitions.h>
#include <lib/crypto/definitions.h>

/// Добавление хэш сумм данных в атрибуты аудита
void addDigestAuditAttrs(const ContextPtr& ctx, const Crypto::Data& digest);
