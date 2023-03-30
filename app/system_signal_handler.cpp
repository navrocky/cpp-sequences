#include "system_signal_handler.h"

#include <csignal>
#include <cstring>

#include <QLoggingCategory>

#include <lib/core/exception.h>

namespace {

Q_LOGGING_CATEGORY(logger, "SystemSignalHandler")

SystemSignalHandler* instance = nullptr;

void sigHandler(int signal)
{
    const char* signalName;
    switch (signal) {
    case SIGTERM:
        signalName = "SIGTERM";
        emit instance->onSigTerm();
        break;
    case SIGHUP:
        signalName = "SIGHUP";
        emit instance->onSigHup();
        break;
    default:
        throw Core::Exception("<326fbd36>");
    }
    qCDebug(logger).noquote() << "<6583f7d9> Signal handled:" << signalName;
}

void handleSignal(int signal)
{
    struct sigaction act;
    memset(&act, 0, sizeof(act));
    act.sa_handler = &sigHandler;
    if (sigaction(SIGTERM, &act, nullptr) != 0)
        throw Core::Exception(QString("<430315da> Cannot intercept signal: %1").arg(signal));
}
}

SystemSignalHandler::SystemSignalHandler(Signals handledSignals)
{
    if (instance)
        throw Core::Exception("<58d3b9a2>");
    instance = this;

    if (handledSignals.testFlag(TERM))
        handleSignal(SIGTERM);
    if (handledSignals.testFlag(HUP))
        handleSignal(SIGHUP);
}

SystemSignalHandler::~SystemSignalHandler() { instance = nullptr; }
