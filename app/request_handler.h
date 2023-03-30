#pragma once

#include "base_request_handler.h"

#include <lib/crypto/definitions.h>

class RequestHandler : public BaseRequestHandler {
public:
    RequestHandler(const Crypto::ProviderPtr& provider);

private:
    HttpPromise handleV2CalcDigest(HttpDataPtr data);
    HttpPromise handleV2RawSign(HttpDataPtr data);
    HttpPromise handleV2RawSignVerify(HttpDataPtr data);
    HttpPromise handleV2CMSSign(HttpDataPtr data);
    HttpPromise handleV2SMCSignVerify(HttpDataPtr data);

    Crypto::ProviderPtr provider;
};
