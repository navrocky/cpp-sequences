#pragma once

#include <map>
#include <optional>

#include <QString>
#include <QVariant>

#include <lib/core/context.h>
#include <lib/crypto/definitions.h>
#include <lib/db/definitions.h>

#include "definitions.h"

namespace CpDss {

// Информация о документе
// Описание структуры: https://dss.cryptopro.ru/docs/articles/rest/signserver/structs/docstruct.html
struct Document {

    struct Signature {
        enum class Type {
            CAdES,
            CMS,
            PDF,
            MSOffice,
            XMLDSig,
            GOST3410,
        };

        Type type = Type::GOST3410;
        IntID certificateId = 0;
        QString pinCode;
        QVariantMap parameters;
    };

    // Документ (в кодировке Base64)
    QByteArray content;
    // Название документа
    QString name;

    // Информация о подписи документа
    std::optional<Signature> signature;
};

class DocumentsService {
public:
    struct Opts {
        Crypto::ProviderNNPtr cryptoProvider;
        CertMetaRepositoryNNPtr certMetaRepo;
        DB::ConnectionNNPtr dbConnection;
    };
    DocumentsService(Opts&& opts);

    // Возвращает результат операции (подпись, хэш, зашифрованный документ)
    QByteArray processDocument(const ContextPtr& ctx, const Document& document);

private:
    QByteArray signDocument(const ContextPtr& ctx, const Document& document);

    Opts opts;
};

}
