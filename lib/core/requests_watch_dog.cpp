#include "requests_watch_dog.h"

#include <QDateTime>
#include <QLoggingCategory>
#include <QMutexLocker>
#include <QThread>

#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/core/logger.h>

namespace {
Q_LOGGING_CATEGORY(log, "HTTP::RequestsWatchDog")
const char* REQUEST_HEARTH_BEAT_KEY = "request_hearth_beat";
}

namespace Core {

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

void RequestsWatchDog::startRequest(const ContextPtr& ctx)
{
    if (watcher)
        watcher->startRequest(ctx);
}

void RequestsWatchDog::stopRequest(const ContextPtr& ctx)
{
    if (watcher)
        watcher->stopRequest(ctx);
}

void RequestsWatchDog::requestHearthBeat(const ContextPtr& ctx)
{
    ctx->state[REQUEST_HEARTH_BEAT_KEY] = QDateTime::currentDateTime();
}

namespace Impl {

QDateTime getRequestHearthBeat(const ContextPtr& ctx) { return ctx->state[REQUEST_HEARTH_BEAT_KEY].toDateTime(); }

Watcher::Watcher(const RequestsWatchDog::Opts& opts)
    : opts(opts)
{
    timer.setInterval(opts.checkIntervalInMsecs);
    connect(&timer, &QTimer::timeout, this, &Watcher::check);
    timer.start();
}

void Watcher::startRequest(const ContextPtr& ctx)
{
    QMutexLocker lock(&mutex);
    RequestsWatchDog::requestHearthBeat(ctx);
    requestCtxs.push_back(ctx);
}

void Watcher::stopRequest(const ContextPtr& ctx)
{
    QMutexLocker lock(&mutex);
    auto it = std::find(requestCtxs.begin(), requestCtxs.end(), ctx);
    if (it == requestCtxs.end())
        throw Core::InternalErrorException("<adb80939>");
    requestCtxs.erase(it);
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
    for (const auto& ctx : requestCtxs) {
        auto reqHearthBeat = getRequestHearthBeat(ctx);
        auto requestDuration = reqHearthBeat.msecsTo(now);
        if (requestDuration > opts.timeLimitInMsecs)
            hungRequests++;
    }
    return hungRequests;
}
}
}
