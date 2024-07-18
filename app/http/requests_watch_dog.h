#pragma once

#include <functional>
#include <map>
#include <memory>

#include <QDateTime>
#include <QMutex>
#include <QObject>
#include <QTimer>

class QThread;

namespace HTTP {

namespace Impl {
class Watcher;
}

using RequestId = int64_t;

class RequestsWatchDog {
public:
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
    std::unique_ptr<QThread> thread;
    std::unique_ptr<Impl::Watcher> watcher;
};

namespace Impl {
class Watcher : public QObject {
    Q_OBJECT
public:
    Watcher(const RequestsWatchDog::Opts& opts);

    void startRequest(RequestId id);
    void stopRequest(RequestId id);

signals:
    void onHung(RequestsWatchDog::HungInfo info);

private slots:
    void check();

private:
    struct Request {
        RequestId id;
        QDateTime startTime;
    };

    int getHungRequestCount();

    QTimer timer;
    RequestsWatchDog::Opts opts;
    std::map<RequestId, Request> requests;
    QMutex mutex;
};
};

}
