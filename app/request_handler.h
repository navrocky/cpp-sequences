#pragma once

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpRequestHandler.h>
#include <lib/3rdparty/http-server/httpRequestRouter.h>
#pragma GCC diagnostic pop

#include <lib/crypto/definitions.h>

class RequestHandler : public HttpRequestHandler {
public:
    RequestHandler(const Crypto::ProviderPtr& provider);

    HttpPromise handle(HttpDataPtr data) override;

private:
    HttpPromise handleNotFound(HttpDataPtr data);

    HttpPromise handleV2CalcDigest(HttpDataPtr data);
    HttpPromise handleV2RawSign(HttpDataPtr data);
    HttpPromise handleV2RawSignVerify(HttpDataPtr data);
    HttpPromise handleV2CMSSign(HttpDataPtr data);
    HttpPromise handleV2SMCSignVerify(HttpDataPtr data);

    HttpRequestRouter router;
    Crypto::ProviderPtr provider;
};
