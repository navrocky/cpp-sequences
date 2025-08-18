#pragma once

#include <lib/audit/definitions.h>
#include <lib/core/definitions.h>
#include <lib/crypto/definitions.h>

#include "cert_info_fetcher.h"

namespace Crypto {

void auditLogCertInfo(const ContextPtr& ctx, const CertInfoFetcher::Info& info);
void addCertInfoAuditAttrs(
    const ContextPtr& ctx, const CertInfoFetcherNNPtr& certInfoFetcher, const QString& certIdOrNameOrAlias);

}
