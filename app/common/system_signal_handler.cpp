#include "system_signal_handler.h"

#include <csignal>
#include <cstring>

#include <QLoggingCategory>

#include <lib/core/exception.h>

namespace {

Q_LOGGING_CATEGORY(logger, "SystemSignalHandler")

SystemSignalHandler* instance = nullptr;

struct SignalDescriptor {
    int index;
    SystemSignalHandler::Signal signal;
    const char* name;
};

static const SignalDescriptor descriptors[] {
    { SIGTERM, SystemSignalHandler::Signal::Term, "SIGTERM" },
    { SIGHUP, SystemSignalHandler::Signal::Hup, "SIGHUP" },
    { SIGINT, SystemSignalHandler::Signal::Int, "SIGINT" },
};

template <typename T>
const SignalDescriptor& findDescriptor(const T& predicate)
{
    auto it = std::find_if(std::begin(descriptors), std::end(descriptors), predicate);
    if (it != std::end(descriptors))
        return *it;
    else
        throw Core::InternalErrorException("<d5238258> Signal descriptor not found");
}

void sigHandler(int signal)
{
    auto d = findDescriptor([&](const SignalDescriptor& d) { return d.index == signal; });
    qCDebug(logger).noquote() << "<6583f7d9> Signal handled:" << d.name;
    emit instance->onSignal(d.signal);
}

void handleSignal(int signal)
{
    struct sigaction act;
    memset(&act, 0, sizeof(act));
    act.sa_handler = &sigHandler;
    if (sigaction(signal, &act, nullptr) != 0)
        throw Core::InternalErrorException(QString("<430315da> Cannot intercept signal: %1").arg(signal));
}
}

SystemSignalHandler::SystemSignalHandler(Signals handledSignals)
{
    if (instance)
        throw Core::InternalErrorException("<58d3b9a2> Double instance creation");
    instance = this;
    for (const auto d : descriptors) {
        if (handledSignals.testFlag(d.signal))
            handleSignal(d.index);
    }
}

SystemSignalHandler::~SystemSignalHandler() { instance = nullptr; }
