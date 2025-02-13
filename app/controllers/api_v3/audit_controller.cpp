#include "audit_controller.h"

#include <lib/3rdparty/http-server/httpData.h>
#include <lib/audit/action_descriptor.h>
#include <lib/core/json_tools.h>
#include <lib/core/unreacheable.h>

namespace ApiV3 {

AuditController::AuditController(const HTTP::RequestHandlerPtr& requestHandler)
    : HTTP::ApiController(requestHandler, { .basePath = "/v3/audit" })
{
    addRoute(Method::Get, "action_descriptors", {}, this, &AuditController::getActionDescriptors);
    addRoute(Method::Get, "action_attr_descriptors", {}, this, &AuditController::getActionAttrDescriptors);
}

HttpPromise AuditController::getActionDescriptors(HttpDataPtr data)
{
    data->response->setStatus(HttpStatus::Ok, toJsonDocument(Audit::getAllActions()));
    return HttpPromise::resolve(data);
}

HttpPromise AuditController::getActionAttrDescriptors(HttpDataPtr data)
{
    data->response->setStatus(HttpStatus::Ok, toJsonDocument(Audit::getAllAttributes()));
    return HttpPromise::resolve(data);
}

}

QJsonValue operator>>(Audit::AttrType t, const ToJsonMarker&)
{
    switch (t) {
        case Audit::AttrType::BOOL:
            return "BOOL";
        case Audit::AttrType::FLOAT:
            return "FLOAT";
        case Audit::AttrType::INT:
            return "INT";
        case Audit::AttrType::OBJECT:
            return "OBJECT";
        case Audit::AttrType::STRING:
            return "STRING";
    }
    std::unreachable();
}

QJsonValue operator>>(const Audit::ActionAttrDescriptor& d, const ToJsonMarker&)
{
    QJsonObject o;
    o["name"] = d.name;
    o["title"] = d.title;
    o["type"] = d.type >> toJson();
    return o;
}

QJsonValue operator>>(const Audit::ActionDescriptor& d, const ToJsonMarker&)
{
    QJsonObject o;
    o["name"] = d.name;
    o["title"] = d.title;
    return o;
}
