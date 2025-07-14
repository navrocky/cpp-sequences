#include "requests_watch_dog.h"

#include <QLoggingCategory>
#include <QMutexLocker>
#include <QThread>

#include <lib/core/logger.h>

namespace {
Q_LOGGING_CATEGORY(log, "HTTP::RequestsWatchDog")
}

namespace HTTP {

RequestsWatchDog::RequestsWatchDog(const Opts& opts)
{
    Core::logInit(log, "<773ea83e>",
        {
            LOG_VAR(opts.checkIntervalInMsecs),
            LOG_VAR(opts.timeLimitInMsecs),
        });

    if (opts.checkIntervalInMsecs == 0) {
        qCDebug(log) << "<54c2f2eb> Disabled";
        return;
    }

    thread.reset(new QThread());
    watcher.reset(new Impl::Watcher(opts));
    watcher->moveToThread(thread.get());
    thread->start();
}

RequestsWatchDog::~RequestsWatchDog()
{
    if (thread) {
        thread->quit();
        thread->wait();
    }
}

void RequestsWatchDog::startRequest(RequestId id)
{
    if (watcher)
        watcher->startRequest(id);
}

void RequestsWatchDog::stopRequest(RequestId id)
{
    if (watcher)
        watcher->stopRequest(id);
}

namespace Impl {

Watcher::Watcher(const RequestsWatchDog::Opts& opts)
    : opts(opts)
{
    timer.setInterval(opts.checkIntervalInMsecs);
    connect(&timer, &QTimer::timeout, this, &Watcher::check);
    timer.start();
}

void Watcher::startRequest(RequestId id)
{
    QMutexLocker lock(&mutex);
    requests[id] = {
        .id = id,
        .startTime = QDateTime::currentDateTime(),
    };
}

void Watcher::stopRequest(RequestId id)
{
    QMutexLocker lock(&mutex);
    requests.erase(id);
}

void Watcher::check()
{
    auto count = getHungRequestCount();
    RequestsWatchDog::HungInfo info = { .requestCount = count };
    if (count > 0) {
        qCCritical(log) << "<1a618167> There are" << info.requestCount << "hung request(s) for" << opts.timeLimitInMsecs
                        << "msec";
        if (opts.onHung)
            opts.onHung(info);
    }
}

int Watcher::getHungRequestCount()
{
    QMutexLocker lock(&mutex);
    auto now = QDateTime::currentDateTime();
    int hungRequests = 0;
    for (const auto& p : requests) {
        auto requestDuration = p.second.startTime.msecsTo(now);
        if (requestDuration > opts.timeLimitInMsecs)
            hungRequests++;
    }
    return hungRequests;
}
}
}
