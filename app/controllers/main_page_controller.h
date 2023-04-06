#pragma once

#include <common/http_controller.h>

class MainPageController : public HttpController {
    Q_OBJECT
public:
    MainPageController(const RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

private:
    HttpPromise mainPage(HttpDataPtr data);
};
