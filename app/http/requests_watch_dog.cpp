#include "requests_watch_dog.h"

#include <QMutexLocker>
#include <QThread>

#include <QLoggingCategory>

namespace {
Q_LOGGING_CATEGORY(log, "RequestsWatchDog")
}

namespace HTTP {

RequestsWatchDog::RequestsWatchDog(const Opts& opts)
    : opts(opts)
    , thread(QThread::create([this]() { watchThread(); }))
{
    qCInfo(log).nospace() << "<773ea83e> Initialized: checkIntervalInMsecs=" << opts.checkIntervalInMsecs
                           << ", timeLimitInMsecs=" << opts.timeLimitInMsecs;
    thread->start();
}

RequestsWatchDog::~RequestsWatchDog()
{
    finish = true;
    thread->wait();
}

void RequestsWatchDog::startRequest(RequestId id)
{
    QMutexLocker lock(&mutex);
    requests[id] = {
        .id = id,
        .startTime = QDateTime::currentDateTime(),
    };
}

void RequestsWatchDog::stopRequest(RequestId id)
{
    QMutexLocker lock(&mutex);
    requests.erase(id);
}

void RequestsWatchDog::watchThread()
{
    while (!finish) {
        auto count = getHungRequestCount();
        HungInfo info = { .requestCount = count };
        if (count > 0) {
            qCCritical(log) << "<1a618167> There are" << info.requestCount << "hung request(s) for"
                            << opts.timeLimitInMsecs << "msec";
            if (opts.onHung)
                opts.onHung(info);
        }
        QThread::msleep(opts.checkIntervalInMsecs);
    }
}

int RequestsWatchDog::getHungRequestCount()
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
