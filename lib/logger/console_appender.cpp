#include "console_appender.h"

#ifdef USE_CURSES
#include <curses.h>
#endif
#include <iostream>
#include <unistd.h>

#include <lib/core/exception.h>

#include "message_formatter.h"

namespace Log {

bool isColorsSupported()
{
#ifdef USE_CURSES
    if (!initscr())
        return false;
    auto hasColors = has_colors();
    endwin();
    return hasColors;
#else
    bool isTTY = isatty(fileno(stdout)) && isatty(fileno(stderr));
    if (!isTTY)
        return false;

    auto colorTerm = std::getenv("COLORTERM");
    if (colorTerm) {
        if (strcmp(colorTerm, "truecolor") == 0)
            return true;
        if (strcmp(colorTerm, "24bit") == 0)
            return true;
        std::cerr << "<e3e75fa3> Unsupported COLORTERM value: " << colorTerm;
    }

    auto term = std::getenv("TERM");
    if (term) {
        auto termStr = QString::fromLocal8Bit(term);
        if (termStr.startsWith("xterm") || termStr.startsWith("tmux") || termStr.startsWith("screen"))
            return true;
        std::cerr << "<ddd0107d> Unsupported TERM value: " << term;
    }
    return false;
#endif
}

const char* colorEnd = "\033[m";
QString colorBegin(const QString& code) { return QString("\033[%1m").arg(code); }

QString getColoredString(Qt::GlobalColor color, const QString& s)
{
    switch (color) {
        case Qt::color0:
            return s;
        case Qt::black:
            return colorBegin("30") + s + colorEnd;
        case Qt::white:
            return colorBegin("1;37") + s + colorEnd;
        case Qt::darkGray:
            return colorBegin("1;30") + s + colorEnd;
        case Qt::gray:
            return colorBegin("37") + s + colorEnd;
        case Qt::lightGray:
            return colorBegin("37") + s + colorEnd;
        case Qt::red:
            return colorBegin("1;31") + s + colorEnd;
        case Qt::green:
            return colorBegin("1;32") + s + colorEnd;
        case Qt::blue:
            return colorBegin("1;34") + s + colorEnd;
        case Qt::cyan:
            return colorBegin("1;36") + s + colorEnd;
        case Qt::magenta:
            return colorBegin("1;35") + s + colorEnd;
        case Qt::yellow:
            return colorBegin("1;33") + s + colorEnd;
        case Qt::darkRed:
            return colorBegin("31") + s + colorEnd;
        case Qt::darkGreen:
            return colorBegin("32") + s + colorEnd;
        case Qt::darkBlue:
            return colorBegin("34") + s + colorEnd;
        case Qt::darkCyan:
            return colorBegin("36") + s + colorEnd;
        case Qt::darkMagenta:
            return colorBegin("35") + s + colorEnd;
        case Qt::darkYellow:
            return colorBegin("33") + s + colorEnd;
        default:
            throw Core::Exception(
                Core::StdError::InternalError, QString("<a139fc87> Unsupported color code: %1").arg(color));
    }
}

std::ostream& getStreamForLevel(QtMsgType level)
{
    switch (level) {
        case QtDebugMsg:
        case QtInfoMsg:
            return std::cout;
        case QtWarningMsg:
        case QtFatalMsg:
        case QtCriticalMsg:
            return std::cerr;
        default:
            throw Core::Exception(Core::StdError::InternalError, "<997eb461>");
    }
}

ConsoleAppender::ConsoleAppender(const MessageFormatterPtr& formatter)
    : formatter(formatter)
    , colorsSupported(isColorsSupported())
    , colorMode(ColorsAuto)
{
}

void ConsoleAppender::append(const Message& msg)
{
    auto blocks = formatter->formatMessage(msg);
    std::ostream& s = getStreamForLevel(msg.level);
    for (const auto& b : blocks) {
        if (colorsSupported) {
            s << getColoredString(b.color, b.text).toLocal8Bit().data();
        } else {
            s << b.text.toLocal8Bit().data();
        }
    }
    s << std::endl;
}

void ConsoleAppender::setColorMode(ColorMode mode)
{
    if (colorMode == mode)
        return;
    colorMode = mode;
    switch (mode) {
        case ColorsOff:
            colorsSupported = false;
            break;
        case ColorsOn:
            colorsSupported = true;
            break;
        case ColorsAuto:
            colorsSupported = isColorsSupported();
            break;
    }
}

}
