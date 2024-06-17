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
}

void GracefulShutdown::shutdown()
{
    auto prev = shutdownActive.exchange(true);
    if (prev) {
        qCWarning(log) << "Already in terminating state";
        return;
    }

    QTimer::singleShot(timeoutInMs, this, &GracefulShutdown::onCloseByTimeout);

    qCDebug(log) << "<139758e4> Close HTTP server";
    httpServer->close();

    if (requestsInFlight == 0) {
        emit onClose();
    } else {
        qCInfo(log) << "<ce120e9b> Shutdown started";
    }
}

void GracefulShutdown::onRequestsInFlightChanged(int v)
{
    requestsInFlight = v;
    if (shutdownActive && v == 0) {
        qCDebug(log) << "<81769003> All requests finished";
        emit onClose();
    }
}
