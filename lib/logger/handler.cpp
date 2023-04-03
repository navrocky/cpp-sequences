#include "handler.h"

#include <vector>

#include <QtGlobal>

#include <lib/core/exception.h>

#include "appender.h"
#include "log_level.h"

namespace Log {

struct HandlerImpl {
    QtMessageHandler oldHandler;
    QtMsgType logLevel;
    std::vector<AppenderPtr> appenders;
};

HandlerImpl* instance = nullptr;

void qtMessageHandler(QtMsgType type, const QMessageLogContext& ctx, const QString& message)
{
    if (!isLevelEnabled(type, instance->logLevel))
        return;
    for (const auto& appender : instance->appenders) {
        appender->append(type, ctx, message);
    }
}

Handler::Handler()
    : d(new HandlerImpl)
{
    if (instance)
        throw Core::Exception("<11697185> Double creation of log handler");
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
