#pragma once

#include <http/base_static_controller.h>

class StaticController : public HTTP::BaseStaticController {
    Q_OBJECT
public:
    StaticController(const HTTP::RequestHandlerPtr& requestHandler);
};
