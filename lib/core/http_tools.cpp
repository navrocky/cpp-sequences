#include "http_tools.h"

#include <functional>
#include <optional>
#include <variant>

#include <QRegularExpression>

#include "exception.h"

using namespace std;

namespace Core {

// BNF of path:
// <path> ::= <part> <path>?
// <part> ::= "/" (<ident> | <var> | "*")?
// <ident> ::= [A-Za-z0-9-]+
// <var> ::= "{" <ident> "}"

class ParserStream {
public:
    ParserStream(const QString& s)
        : s(s)
    {
    }

    optional<QChar> getNextChar()
    {
        if (isFinished())
            return std::nullopt;
        return s[ptr++];
    }

    bool isFinished() const { return ptr >= s.length(); };

    int ptr = 0;

    QString readString(const function<bool(QChar)>& testFunc)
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

    bool tryToken(const QString& token)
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

    [[noreturn]]
    void throwError(const QString& message)
    {
        throw Core::IllegalArgumentException(QString("%1, pos=%2").arg(message).arg(ptr));
    }

private:
    QString s;
};

QString parseIdent(ParserStream& s)
{
    return s.readString([](QChar ch) {
        return (ch >= QChar('A') && ch <= QChar('Z')) || (ch >= QChar('a') && ch <= QChar('z'))
            || (ch >= QChar('0') && ch <= QChar('9')) || ch == QChar('-') || ch == QChar('_') || ch == QChar('.');
    });
}

QString parseVar(ParserStream& s)
{
    auto oldPtr = s.ptr;
    if (!s.tryToken("{")) {
        s.ptr = oldPtr;
        return QString();
    }
    auto ident = parseIdent(s);
    if (ident.isEmpty()) {
        s.ptr = oldPtr;
        return QString();
    }
    if (!s.tryToken("}")) {
        s.ptr = oldPtr;
        return QString();
    }
    return ident;
}

struct IdentPart {
    QString name;
};
struct VarPart {
    QString name;
};

struct AnyPathPart {
    QString name;
};

struct EmptyPart {
    QString name;
};

using PathPart = std::variant<IdentPart, VarPart, AnyPathPart, EmptyPart>;

optional<PathPart> parsePathPart(ParserStream& s)
{
    if (!s.tryToken("/"))
        s.throwError("<3121dc99> Expected \"/\"");
    auto var = parseVar(s);
    if (!var.isEmpty())
        return VarPart { var };
    auto ident = parseIdent(s);
    if (!ident.isEmpty())
        return IdentPart { ident };
    if (s.tryToken("**"))
        return AnyPathPart {};
    return EmptyPart {};
}

vector<PathPart> parsePath(ParserStream& s)
{
    vector<PathPart> path;
    while (!s.isFinished()) {
        auto part = parsePathPart(s);
        if (!part)
            s.throwError("<e035a88f> Expected path part");
        path.push_back(*part);
    }
    return path;
}

QString convertRouteToRx(const QString& route)
{
    ParserStream ps(route);
    try {
        auto path = parsePath(ps);
        if (path.empty())
            throw Core::IllegalArgumentException("<cb189f15> Empty path");

        QString pathRx = "^";

        for (size_t i = 0; i < path.size(); i++) {
            auto p = path[i];
            bool isLast = i == path.size() - 1;

            pathRx += "\\/";
            if (holds_alternative<IdentPart>(p)) {
                pathRx += QRegularExpression::escape(get<IdentPart>(p).name);
            } else if (holds_alternative<VarPart>(p)) {
                pathRx += QString("(?<%1>[^/]+)").arg(get<VarPart>(p).name);
            } else if (holds_alternative<AnyPathPart>(p)) {
                if (!isLast)
                    throw Core::IllegalArgumentException("<00151f0d> Any path marker \"**\" must be last in the path");
                pathRx += ".*";
            } else if (holds_alternative<EmptyPart>(p)) {
                // empty
            } else {
                throw Core::InternalErrorException("<e1b120e9>");
            }

            if (isLast && !holds_alternative<AnyPathPart>(p) && !holds_alternative<EmptyPart>(p))
                pathRx += "\\/?";
        }
        pathRx += "$";

        if (!QRegularExpression(pathRx).isValid())
            throw InternalErrorException(QString("<013c5c3f> Invalid RX=\"%1\" for route=\"%2\"").arg(pathRx, route));

        return pathRx;
    } catch (const Core::IllegalArgumentException& e) {
        throw Core::IllegalArgumentException(QString("%1, path=%2").arg(e.what(), route));
    }
}

QString joinPath(const QString& left, const QString& right)
{
    return !left.endsWith("/") && !right.startsWith("/") ? left + "/" + right : left + right;
}

}
