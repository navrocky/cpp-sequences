#pragma once

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpServer.h>
#pragma GCC diagnostic pop

#include "common/request_handler.h"

class GracefulShutdown : public QObject {
    Q_OBJECT
public:
    GracefulShutdown(HttpServer& httpServer, const RequestHandler& requestHandler, int timeoutInMs = 10000);

public slots:
    void shutdown();

private slots:
    void onRequestsInFlightChanged(int);

private:
    void close();
    void closeByTimeout();

    HttpServer& httpServer;
    const RequestHandler& requestHandler;
    std::atomic_bool shutdownActive;
    int requestsInFlight;
    int timeoutInMs;
};
