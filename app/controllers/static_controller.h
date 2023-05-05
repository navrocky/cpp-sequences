#pragma once

#include "../common/base_static_controller.h"

class StaticController : public BaseStaticController {
    Q_OBJECT
public:
    StaticController(const RequestHandlerPtr& requestHandler);
};
