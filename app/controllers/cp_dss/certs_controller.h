#pragma once

#include <http/api_controller.h>
#include <lib/cp_dss/definitions.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>

namespace CpDss {

class CertsController : public HTTP::ApiController {
public:
    struct Opts {
        CpDss::CertificatesServiceNNPtr certificatesService;
        CpDss::DocumentsServiceNNPtr documentsService;
    };

    CertsController(const HTTP::RequestHandlerPtr& requestHandler, const Opts& opts);

private:
    HttpPromise getCertificates(HttpDataPtr data);
    HttpPromise postDocuments(HttpDataPtr data);

    Opts opts;
};

}
