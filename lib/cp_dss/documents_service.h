#pragma once

#include <lib/app/services/definitions.h>
#include <lib/core/context.h>
#include <lib/crypto/definitions.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>
#include <lib/two_factor/definitions.h>

#include "definitions.h"
#include "model.h"

namespace CpDss {

class DocumentsService {
public:
    struct Opts {
        Crypto::ProviderNNPtr cryptoProvider;
        CertMetaRepositoryNNPtr certMetaRepo;
        DB::ConnectionNNPtr dbConnection;
        TwoFactor::ServicePtr twoFactorService;
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        App::Services::SignMetricsServiceNNPtr signMetricsService;
    };
    DocumentsService(Opts&& opts);

    // Возвращает результат операции (подпись, хэш, зашифрованный документ)
    QByteArray processDocument(const ContextPtr& ctx, const Document& document);

private:
    QByteArray signDocument(const ContextPtr& ctx, const Document& document);

    Opts opts;
};

}
