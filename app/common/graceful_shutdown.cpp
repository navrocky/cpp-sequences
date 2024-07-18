#include "graceful_shutdown.h"

#include <QLoggingCategory>
#include <QTimer>

#include <http/request_handler.h>

namespace {
Q_LOGGING_CATEGORY(log, "GracefulShutdown")
}

GracefulShutdown::GracefulShutdown(const std::shared_ptr<HttpServer>& httpServer,
                                   const HTTP::RequestHandlerPtr& requestHandler,
                                   int timeoutInMs)
    : httpServer(httpServer)
    , requestHandler(requestHandler)
    , shutdownActive(false)
    , requestsInFlight(0)
    , timeoutInMs(timeoutInMs)
{
    connect(requestHandler.get(), &HTTP::RequestHandler::requestsInFlightChanged, this,
        &GracefulShutdown::onRequestsInFlightChanged);
    connect(&timer, &QTimer::timeout, this, &GracefulShutdown::onTimeout);
}

void GracefulShutdown::shutdown()
{
    auto prev = shutdownActive.exchange(true);
    if (prev) {
        qCWarning(log) << "Already in terminating state";
        return;
    }

    qCDebug(log) << "<139758e4> Close HTTP server";
    httpServer->close();

    if (requestsInFlight == 0) {
        emit onClose();
    } else {
        timer.start(timeoutInMs);
        qCInfo(log) << "<ce120e9b> Shutdown started. Requests in flight:" << requestsInFlight;
    }
}

void GracefulShutdown::onRequestsInFlightChanged(int v)
{
    requestsInFlight = v;
    if (!shutdownActive)
        return;
    timer.stop();
    if (v == 0) {
        qCDebug(log) << "<81769003> All requests finished";
        emit onClose();
    } else {
        qCInfo(log) << "<cd4dde29> Shutdown in progress... Requests in flight:" << requestsInFlight;
        timer.start(timeoutInMs);
    }
}

void GracefulShutdown::onTimeout()
{
    timer.stop();
    emit onCloseByTimeout();
}
