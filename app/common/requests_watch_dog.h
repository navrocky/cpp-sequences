#pragma once

#include <functional>
#include <map>
#include <memory>

#include <QDateTime>
#include <QMutex>

class QThread;

class RequestsWatchDog {
public:
    using RequestId = int64_t;

    struct HungInfo {
        int requestCount = 0;
    };

    struct Opts {
        int checkIntervalInMsecs = 1000;
        int timeLimitInMsecs = 20000;
        std::function<void(const HungInfo&)> onHung;
    };

    RequestsWatchDog(const Opts& opts);
    ~RequestsWatchDog();

    void startRequest(RequestId id);
    void stopRequest(RequestId id);

private:
    struct Request {
        RequestId id;
        QDateTime startTime;
    };

    void watchThread();

    int getHungRequestCount();

    Opts opts;
    std::unique_ptr<QThread> thread;
    std::map<RequestId, Request> requests;
    QMutex mutex;
    bool finish = false;
};

using RequestsWatchDogPtr = std::shared_ptr<RequestsWatchDog>;
