#pragma once

#include <common/http_controller.h>

class MainPageController : public HttpController {
    Q_OBJECT
public:
    MainPageController(RequestHandler* requestHandler, QObject* parent = nullptr);

private:
    HttpPromise mainPage(HttpDataPtr data);
};
