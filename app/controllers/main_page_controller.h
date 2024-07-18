#pragma once

#include <http/controller.h>

class MainPageController : public HTTP::Controller {
    Q_OBJECT
public:
    MainPageController(const HTTP::RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

private:
    HttpPromise mainPage(HttpDataPtr data);
};
