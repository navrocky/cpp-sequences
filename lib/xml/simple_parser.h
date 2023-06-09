#pragma once

#include <functional>
#include <vector>

#include <QString>

#include <lib/core/exception.h>

namespace XML {

class ParseError : public Core::Exception {
public:
    ParseError(const QString& message, const QString& xml, int pos);

    int getPos() const { return pos; }

private:
    QString getSample(const QString& xml, int pos, int sampleSize) const;

    int pos;
};

struct ParsedAttr {
    QString name;
    QString value;
};

struct ParsedElement {
    QString name;
    std::vector<ParsedAttr> attrs;
    bool closed;
};

struct ParsedPI {
    QString name;
    std::vector<ParsedAttr> attrs;
};

struct ParsedElementEnd {
    QString name;
};

class SimpleParser {
public:
    SimpleParser(const QString& xml);

    std::function<void(const ParsedPI&)> onPI;
    std::function<void(const ParsedElement&)> onElem;
    std::function<void(const ParsedElementEnd&)> onElemEnd;
    std::function<void(const QString&)> onContent;
    std::function<void(const QString&)> onCData;

    void parse();

private:
    bool readChar(int& p, QChar& ch) const;
    bool readString(int& p, QString& out, const std::function<bool(QChar)>& isCharSuit) const;
    bool expectSymbol(int& p, const QString& s) const;
    bool skipSpace(int& p) const;
    bool parseSpace(int& p, QString& space) const;
    bool parseName(int& p, QString& name) const;
    bool parseAttr(int& p, ParsedAttr& attr) const;
    bool parseQuotedString(int& p, QString& str) const;
    bool parseElement(int& p, ParsedElement& element) const;
    bool parseElementEnd(int& p, ParsedElementEnd& elemEnd) const;
    bool parsePI(int& p, ParsedPI& pi) const;
    bool parseContent(int& p, QString& content) const;
    bool parseCData(int& p, QString& content) const;

    QString xml;
};

}
