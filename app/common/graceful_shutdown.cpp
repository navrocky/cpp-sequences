#include "graceful_shutdown.h"

#include <QLoggingCategory>
#include <QTimer>

#include <common/request_handler.h>

namespace {
Q_LOGGING_CATEGORY(log, "GracefulShutdown")
}

GracefulShutdown::GracefulShutdown(
    const std::shared_ptr<HttpServer>& httpServer, const RequestHandlerPtr& requestHandler, int timeoutInMs)
    : httpServer(httpServer)
    , requestHandler(requestHandler)
    , shutdownActive(false)
    , requestsInFlight(0)
    , timeoutInMs(timeoutInMs)
{
    connect(
        requestHandler.get(), &RequestHandler::requestsInFlightChanged, this, &GracefulShutdown::onRequestsInFlightChanged);
}

void GracefulShutdown::shutdown()
{
    auto prev = shutdownActive.exchange(true);
    if (prev) {
        qCWarning(log) << "Already in terminating state";
        return;
    }

    QTimer::singleShot(timeoutInMs, this, &GracefulShutdown::closeByTimeout);

    qCDebug(log) << "<139758e4> Close HTTP server";
    httpServer->close();

    if (requestsInFlight == 0) {
        close();
    } else {
        qCInfo(log) << "<ce120e9b> Shutdown started";
    }
}

void GracefulShutdown::onRequestsInFlightChanged(int v)
{
    requestsInFlight = v;
    if (shutdownActive && v == 0) {
        qCDebug(log) << "<81769003> All requests finished";
        close();
    }
}

void GracefulShutdown::close()
{
    qCDebug(log) << "<26bc7616> Close application";
    QCoreApplication::exit();
}

void GracefulShutdown::closeByTimeout()
{
    qCWarning(log) << "<d0f22e85> Timeout reached. Terminating with exit code 1";
    exit(1);
}
