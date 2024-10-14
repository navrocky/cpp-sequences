#pragma once

#include <http/api_controller.h>
#include <lib/audit/definitions.h>
#include <lib/cp_dss/definitions.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>

namespace CpDss {

class CertsController : public HTTP::ApiController {
public:
    struct Opts {
        CpDss::CertificatesServiceNNPtr certificatesService;
        Audit::LogNNPtr auditLog;
    };

    CertsController(const HTTP::RequestHandlerPtr& requestHandler, const Opts& opts);

private:
    HttpPromise getCertificates(HttpDataPtr data);
    HttpPromise getCertificate(HttpDataPtr data);
    HttpPromise pinValidate(HttpDataPtr data);

    Opts opts;
};

}
