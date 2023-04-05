#include "graceful_shutdown.h"

#include <QLoggingCategory>
#include <QTimer>

namespace {
Q_LOGGING_CATEGORY(log, "GracefulShutdown")
}

GracefulShutdown::GracefulShutdown(HttpServer& httpServer, const RequestHandler& requestHandler, int timeoutInMs)
    : httpServer(httpServer)
    , requestHandler(requestHandler)
    , shutdownActive(false)
    , requestsInFlight(0)
    , timeoutInMs(timeoutInMs)
{
    connect(
        &requestHandler, &RequestHandler::requestsInFlightChanged, this, &GracefulShutdown::onRequestsInFlightChanged);
}

void GracefulShutdown::shutdown()
{
    auto prev = shutdownActive.exchange(true);
    if (prev) {
        qCInfo(log) << "Already in terminating state";
        return;
    }

    QTimer::singleShot(timeoutInMs, this, &GracefulShutdown::closeByTimeout);

    qCInfo(log) << "<139758e4> Close HTTP server";
    httpServer.close();

    if (requestsInFlight == 0) {
        close();
    } else {
        qCInfo(log) << "<26bc7616> Shutdown started";
    }
}

void GracefulShutdown::onRequestsInFlightChanged(int v)
{
    requestsInFlight = v;
    if (shutdownActive && v == 0) {
        qCDebug(log) << "<26bc7616> All requests finished";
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
