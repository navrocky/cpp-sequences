#pragma once

#include <QFlags>
#include <QObject>

class SystemSignalHandler : public QObject {
    Q_OBJECT
public:
    enum Signal {
        Term = 1 << 1,
        Hup = 1 << 2,
        Int = 1 << 3
    };
    Q_DECLARE_FLAGS(Signals, Signal)

    SystemSignalHandler(Signals handledSignals);
    ~SystemSignalHandler();

signals:
    void onSignal(SystemSignalHandler::Signal);
};

Q_DECLARE_OPERATORS_FOR_FLAGS(SystemSignalHandler::Signals)
