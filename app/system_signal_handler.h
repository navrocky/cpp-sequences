#pragma once

#include <QFlags>
#include <QObject>

class SystemSignalHandler : public QObject {
    Q_OBJECT
public:
    enum Signal {
        TERM = 1,
        HUP = 2
    };
    Q_DECLARE_FLAGS(Signals, Signal)

    SystemSignalHandler(Signals handledSignals);
    ~SystemSignalHandler();

signals:
    void onSigTerm();
    void onSigHup();
};

Q_DECLARE_OPERATORS_FOR_FLAGS(SystemSignalHandler::Signals)
