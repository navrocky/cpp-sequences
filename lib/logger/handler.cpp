#include "handler.h"

#include <map>
#include <vector>

#include <QtGlobal>

#include <lib/core/exception.h>

#include <QThread>

#include "appender.h"
#include "log_level.h"
#include "thread_map.h"

namespace Log {

struct HandlerImpl {
    QtMessageHandler oldHandler;
    QtMsgType logLevel;
    std::vector<AppenderPtr> appenders;
    ThreadMap threadMap;
};

HandlerImpl* instance = nullptr;

void qtMessageHandler(QtMsgType type, const QMessageLogContext& ctx, const QString& message)
{
    if (!isLevelEnabled(type, instance->logLevel))
        return;

    instance->threadMap.getNumberByHandle(QThread::currentThreadId());

    Message msg { type, ctx, message, instance->threadMap.getNumberByHandle(QThread::currentThreadId()) };

    for (const auto& appender : instance->appenders) {
        appender->append(msg);
    }
}

Handler::Handler()
    : d(new HandlerImpl)
{
    if (instance)
        throw Core::Exception(Core::StdError::InternalError, "<11697185> Double creation of log handler");
    d->logLevel = QtDebugMsg;
    instance = d;
    d->oldHandler = qInstallMessageHandler(&qtMessageHandler);
}

Handler::~Handler()
{
    instance = nullptr;
    qInstallMessageHandler(d->oldHandler);
    delete d;
}

void Handler::addAppender(const AppenderPtr& appender) { d->appenders.push_back(appender); }

void Handler::setLogLevel(QtMsgType level) { d->logLevel = level; }

}
