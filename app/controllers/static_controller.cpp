#include "static_controller.h"

StaticController::StaticController(const HTTP::RequestHandlerPtr& requestHandler)
    : BaseStaticController("/static", requestHandler)
{
    addStaticRoute(Method::Get, "^/css/.*$", false);
}
