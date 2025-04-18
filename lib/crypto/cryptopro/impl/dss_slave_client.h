#pragma once

#include <QNetworkAccessManager>

#include <lib/core/not_null.h>
#include <lib/core/promise.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class DssSlaveClient {
public:
    struct Opts {
        QString baseUrl;
        NotNullPtr<QNetworkAccessManager> networkAccessManager;
    };
    DssSlaveClient(Opts&& opts);

    struct GetAgreeKeyRequest {
        QString fqcnKey;
        QStringList storeKeys;
        QByteArray publicKey;
        QByteArray ukm;
        QString pin;
    };

    struct GetAgreeKeyResponse {
        QByteArray agreeKey;
    };

    Promise<GetAgreeKeyResponse> getAgreeKey(const GetAgreeKeyRequest& request);

private:
    Opts opts;
};

}
}
}
