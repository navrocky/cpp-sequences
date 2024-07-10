#pragma once

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpServer.h>
#pragma GCC diagnostic pop

#include <http/definitions.h>

#include <QTimer>

class GracefulShutdown : public QObject {
    Q_OBJECT
public:
    GracefulShutdown(const std::shared_ptr<HttpServer>& httpServer, const HTTP::RequestHandlerPtr& requestHandler,
        int timeoutInMs = 10000);

public slots:
    void shutdown();

private slots:
    void onRequestsInFlightChanged(int);
    void onTimeout();

signals:
    void onClose();
    void onCloseByTimeout();

private:
    std::shared_ptr<HttpServer> httpServer;
    HTTP::RequestHandlerPtr requestHandler;
    std::atomic_bool shutdownActive;
    int requestsInFlight;
    int timeoutInMs;
    QTimer timer;
};
