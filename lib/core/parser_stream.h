#pragma once

#include <functional>
#include <optional>

#include <QString>

namespace Core {

class ParserStream {
public:

    using TestCharFunc = std::function<bool(QChar)>;

    ParserStream(const QString& s);

    int ptr = 0;

    std::optional<QChar> getNextChar();

    bool isFinished() const;

    QString readString(const TestCharFunc& testFunc);

    void skip(const TestCharFunc& testFunc);
    void skipSpaces();

    static bool isSpace(QChar ch);

    bool tryToken(const QString& token);

    [[noreturn]] void throwError(const QString& message);

private:
    QString s;
};

}
