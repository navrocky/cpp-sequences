#include "simple_parser.h"

#include <lib/core/exception.h>

namespace XML {

SimpleParser::SimpleParser(const QString& xml)
    : xml(xml)
{
}

void SimpleParser::parse()
{
    std::vector<QString> elemStack;

    int p = 0;
    skipSpace(p);
    while (p < xml.size()) {
        ParsedPI pi;
        ParsedElement elem;
        ParsedElementEnd elemEnd;
        QString content;

        if (elemStack.empty() && parsePI(p, pi)) {
            if (onPI)
                onPI(pi);
        } else if (!elemStack.empty() && parseCData(p, content)) {
            if (onCData)
                onCData(content);
        } else if (parseElementEnd(p, elemEnd)) {
            if (elemStack.empty() || elemStack[elemStack.size() - 1] != elemEnd.name)
                throw ParseError(QString("<6c10bfbc> Unexpected element end: %1").arg(elemEnd.name), xml, p);
            elemStack.pop_back();
            if (onElemEnd)
                onElemEnd(elemEnd);
        } else if (parseElement(p, elem)) {
            if (!elem.closed)
                elemStack.push_back(elem.name);
            if (onElem)
                onElem(elem);
        } else if (!elemStack.empty() && parseContent(p, content)) {
            if (onContent)
                onContent(content);
        } else {
            throw ParseError("<f87bf4ca> Unexpected content", xml, p);
        }
        if (elemStack.empty())
            skipSpace(p);
    }
}

bool SimpleParser::readString(int& p, QString& out, const std::function<bool(QChar)>& isCharSuit) const
{
    int p2 = p;
    QChar ch;
    while (readChar(p2, ch)) {
        if (isCharSuit(ch)) {
            out += ch;
        } else {
            p2--;
            break;
        }
    }
    p = p2;
    return !out.isEmpty();
}

bool SimpleParser::parseName(int& p, QString& name) const
{
    return readString(p, name, [](QChar ch) { return ch.isLetterOrNumber() || ch == ':' || ch == '-' || ch == '_'; });
}

bool SimpleParser::parseAttr(int& p, ParsedAttr& attr) const
{
    int p2 = p;
    if (!parseName(p2, attr.name))
        return false;
    skipSpace(p2);
    if (!expectSymbol(p2, "=")) {
        p = p2;
        return true;
    }
    skipSpace(p2);
    if (!parseQuotedString(p2, attr.value))
        throw ParseError("<d6bd7232> Expected quoted string", xml, p2);
    p = p2;
    return true;
}

bool SimpleParser::parseSpace(int& p, QString& space) const
{
    return readString(p, space, [](QChar ch) { return ch == ' ' || ch == '\n' || ch == '\t'; });
}

bool SimpleParser::parseQuotedString(int& p, QString& str) const
{
    int p2 = p;
    if (!expectSymbol(p2, "\""))
        return false;
    QString value;
    readString(p2, value, [](QChar ch) { return ch != "\""; });
    if (!expectSymbol(p2, "\""))
        return false;
    p = p2;
    str = value;
    return true;
}

bool SimpleParser::skipSpace(int& p) const
{
    QString space;
    return parseSpace(p, space);
}

bool SimpleParser::parseElement(int& p, ParsedElement& element) const
{
    int p2 = p;

    if (!expectSymbol(p2, "<"))
        return false;

    skipSpace(p2);

    if (!parseName(p2, element.name))
        throw ParseError("<6fd65175> Element name expected", xml, p2);

    while (true) {
        bool space = skipSpace(p2);
        ParsedAttr attr;
        if (space && parseAttr(p2, attr)) {
            element.attrs.push_back(attr);
        } else if (expectSymbol(p2, "/>")) {
            element.closed = true;
            p = p2;
            return true;
        } else if (expectSymbol(p2, ">")) {
            element.closed = false;
            p = p2;
            return true;
        } else {
            throw ParseError("<c11a8adc> Expected attr or end of element", xml, p2);
        }
    }
}

bool SimpleParser::parseElementEnd(int& p, ParsedElementEnd& elemEnd) const
{
    int p2 = p;
    if (!expectSymbol(p2, "</"))
        return false;
    skipSpace(p2);

    if (!parseName(p2, elemEnd.name))
        throw ParseError("<a49b05bb> Name of element expected", xml, p2);

    skipSpace(p2);

    if (!expectSymbol(p2, ">"))
        throw ParseError("<c04cf538> Closing angle bracket expected", xml, p2);

    p = p2;
    return true;
}

bool SimpleParser::parsePI(int& p, ParsedPI& pi) const
{
    int p2 = p;

    if (!expectSymbol(p2, "<?"))
        return false;

    skipSpace(p2);

    if (!parseName(p2, pi.name))
        throw ParseError("<b2e9e885> Process instruction name expected", xml, p2);

    while (true) {
        bool space = skipSpace(p2);
        ParsedAttr attr;
        if (space && parseAttr(p2, attr)) {
            pi.attrs.push_back(attr);
        } else if (expectSymbol(p2, "?>")) {
            p = p2;
            return true;
        } else {
            throw ParseError("<3f05069f> Expected attr or end of process instruction", xml, p2);
        }
    }
}

bool SimpleParser::parseContent(int& p, QString& content) const
{
    return readString(p, content, [](QChar ch) { return ch != "<"; });
}

bool SimpleParser::parseCData(int& p, QString& content) const
{
    int p2 = p;
    if (!expectSymbol(p2, "<![CDATA["))
        return false;

    while (true) {
        if (expectSymbol(p2, "]]>")) {
            p = p2;
            return true;
        }
        QChar ch;
        if (!readChar(p2, ch))
            throw ParseError("<cc85befd> Cannot read CData content", xml, p2);
        content += ch;
    }
}

bool SimpleParser::readChar(int& p, QChar& ch) const
{
    if (p >= xml.size())
        return false;
    ch = xml[p++];
    return true;
}

bool SimpleParser::expectSymbol(int& p, const QString& s) const
{
    if (xml.mid(p, s.size()) != s)
        return false;
    p += s.size();
    return true;
}

ParseError::ParseError(const QString& message, const QString& xml, int pos)
    : Core::Exception(Core::StdError::IllegalArgument,
          QString("%1, pos: %2, \"... %3 ...\"").arg(message).arg(pos).arg(getSample(xml, pos, 40)))
    , pos(pos)
{
}

QString ParseError::getSample(const QString& xml, int pos, int sampleSize) const
{
    QString sample = xml.mid(pos - sampleSize / 2, sampleSize);
    sample.insert(sampleSize / 2, "*here*");
    return sample;
}

}
