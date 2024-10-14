#pragma once

#include <http/api_controller.h>
#include <lib/cp_dss/definitions.h>
#include <lib/audit/definitions.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>

namespace CpDss {

class DocumentsController : public HTTP::ApiController {
public:
    struct Opts {
        CpDss::DocumentsServiceNNPtr documentsService;
        Audit::LogNNPtr auditLog;
    };

    DocumentsController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts);

private:
    HttpPromise postDocuments(HttpDataPtr data);

    Opts opts;
};

}
