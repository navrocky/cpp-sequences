#pragma once

#include <http/controller.h>

class MainPageController : public HTTP::Controller {
    Q_OBJECT
public:
    MainPageController(const HTTP::RequestHandlerPtr& requestHandler);

private:
    HttpPromise mainPage(HttpDataPtr data);
};
