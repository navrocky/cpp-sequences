#pragma once

#include <lib/crypto/definitions.h>

#include <common/http_controller.h>

class ApiV2Controller : public HttpController {
    Q_OBJECT
public:
    ApiV2Controller(const Crypto::ProviderPtr& provider, RequestHandler* requestHandler, QObject* parent = nullptr);

private:
    HttpPromise calcDigest(HttpDataPtr data);
    HttpPromise rawSign(HttpDataPtr data);
    HttpPromise rawSignVerify(HttpDataPtr data);
    HttpPromise cmsSign(HttpDataPtr data);
    HttpPromise cmsSignVerify(HttpDataPtr data);

    Crypto::ProviderPtr provider;
};
