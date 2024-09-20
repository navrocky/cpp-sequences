#pragma once

#include <http/api_controller.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>

namespace DSS {

class CertsController : public HTTP::ApiController {
public:
    CertsController(const Crypto::ProviderNNPtr& provider,
                    const KeyContainers::KeyContainersServicePtr& keyContainersService,
                    const HTTP::RequestHandlerPtr& requestHandler);

private:
    HttpPromise getCertificates(HttpDataPtr data);

    Crypto::ProviderNNPtr provider;
    KeyContainers::KeyContainersServicePtr keyContainersService;
};

}
