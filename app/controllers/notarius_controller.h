#pragma once

#include <lib/notarius/definitions.h>

#include <http/controller.h>

class NotariusController : public HTTP::Controller {
    Q_OBJECT
public:
    struct Opts {
        HTTP::RequestHandlerNNPtr requestHandler;
        Notarius::ServiceNNPtr notariusService;
    };
    NotariusController(Opts&& opts);

private:
    HttpPromise certificate(HttpDataPtr data);
    HttpPromise sign(HttpDataPtr data);
    HttpPromise verify(HttpDataPtr data);
    HttpPromise componentInfo(HttpDataPtr data);
    HttpPromise healthCheck(HttpDataPtr data);

    Opts opts;
};
