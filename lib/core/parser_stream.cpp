#include "parser_stream.h"

#include "exception.h"

namespace Core {

ParserStream::ParserStream(const QString& s)
    : s(s)
{
}

std::optional<QChar> ParserStream::getNextChar()
{
    if (isFinished())
        return std::nullopt;
    return s[ptr++];
}

bool ParserStream::isFinished() const { return ptr >= s.length(); }

QString ParserStream::readString(const TestCharFunc& testFunc)
{
    QString ident;
    while (true) {
        auto oldPtr = ptr;
        auto ch = getNextChar();
        if (!ch)
            return ident;
        if (!testFunc(*ch)) {
            ptr = oldPtr;
            return ident;
        }
        ident.append(*ch);
    }
}

void ParserStream::skip(const TestCharFunc& testFunc)
{
    while (true) {
        auto oldPtr = ptr;
        auto ch = getNextChar();
        if (!ch)
            return;
        if (!testFunc(*ch)) {
            ptr = oldPtr;
            return;
        }
    }
}

void ParserStream::skipSpaces() { skip(ParserStream::isSpace); }

static QString spaces = " \t\n";

bool ParserStream::isSpace(QChar ch) { return spaces.contains(ch); }

bool ParserStream::tryToken(const QString& token)
{
    auto oldPtr = ptr;
    for (int i = 0; i < token.length(); i++) {
        auto ch = getNextChar();
        if (!ch || *ch != token[i]) {
            ptr = oldPtr;
            return false;
        }
    }
    return true;
}

void ParserStream::throwError(const QString& message)
{
    throw Core::IllegalArgumentException(QString("%1, pos=%2").arg(message).arg(ptr));
}
}
