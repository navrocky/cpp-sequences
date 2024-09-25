#pragma once

#include <http/api_controller.h>
#include <lib/cp_dss/definitions.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>

namespace DSS {

class CertsController : public HTTP::ApiController {
public:
    CertsController(
        const HTTP::RequestHandlerPtr& requestHandler, const CpDss::CertificatesServiceNNPtr& certificatesService);

private:
    HttpPromise getCertificates(HttpDataPtr data);

    CpDss::CertificatesServiceNNPtr certificatesService;
};

}
