#pragma once

#include <http/api_controller.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>

namespace DSS {

class CertsController : public HTTP::ApiController {
public:
    CertsController(const Crypto::ProviderPtr& provider,
                    const KeyContainers::KeyContainersServicePtr& keyContainersService,
                    const HTTP::RequestHandlerPtr& requestHandler);

private:
    HttpPromise getCertificates(HttpDataPtr data);

    Crypto::ProviderPtr provider;
    KeyContainers::KeyContainersServicePtr keyContainersService;
};

}
