#pragma once

#include <functional>
#include <memory>
#include <vector>

#include <QMutex>
#include <QObject>
#include <QTimer>

#include <lib/core/definitions.h>

class QThread;

namespace Core {

namespace Impl {
class Watcher;
}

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

    void startRequest(const ContextPtr& ctx);
    void stopRequest(const ContextPtr& ctx);

    static void requestHearthBeat(const ContextPtr& ctx);

private:
    std::unique_ptr<QThread> thread;
    std::unique_ptr<Impl::Watcher> watcher;
};

namespace Impl {
class Watcher : public QObject {
    Q_OBJECT
public:
    Watcher(const RequestsWatchDog::Opts& opts);

    void startRequest(const ContextPtr& ctx);
    void stopRequest(const ContextPtr& ctx);

signals:
    void onHung(RequestsWatchDog::HungInfo info);

private slots:
    void check();

private:
    int getHungRequestCount();

    QTimer timer;
    RequestsWatchDog::Opts opts;
    std::vector<ContextPtr> requestCtxs;
    QMutex mutex;
};
};

}
