#pragma once

#include "appender.h"
#include "definitions.h"

namespace Log {

class ConsoleAppender : public Appender {
public:
    enum ColorMode {
        ColorsOn,
        ColorsOff,
        ColorsAuto
    };

    ConsoleAppender(const MessageFormatterPtr& formatter);

    void append(QtMsgType, const QMessageLogContext&, const QString&) override;

    void setColorMode(ColorMode mode);

private:
    MessageFormatterPtr formatter;
    bool colorsSupported;
    ColorMode colorMode;
};

}
