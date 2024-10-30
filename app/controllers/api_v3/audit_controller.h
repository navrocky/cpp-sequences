#pragma once

#include <http/api_controller.h>

namespace ApiV3 {

class AuditController : public HTTP::ApiController {
    Q_OBJECT
public:
    AuditController(const HTTP::RequestHandlerPtr& requestHandler);

private:
    HttpPromise getActionDescriptors(HttpDataPtr data);
    HttpPromise getActionAttrDescriptors(HttpDataPtr data);
};

}
