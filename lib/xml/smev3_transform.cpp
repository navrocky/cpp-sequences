#include "smev3_transform.h"

#include <memory>
#include <unordered_map>

#include <libxml/xmlreader.h>

#include <QLoggingCategory>
#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include "string.h"
#include "writer.h"

namespace XML {

static QLoggingCategory logger("XML::Smev3Transform");

namespace {

QString escapeGt(bool inBlock, QChar prevCh)
{
    bool need = prevCh == QChar() || prevCh == ']';
    if (inBlock) {
        need = need || prevCh == '<' || prevCh == '>' || prevCh == '&';
    }
    return need ? "&gt;" : ">";
}

QString escapeAllOrBlock(const QString& s, bool inBlock)
{
    QString result;
    QChar prevCh;

    for (int i = 0; i < s.length(); i++) {
        auto ch = s[i];

        if (ch == '<')
            result += "&lt;";
        else if (ch == '&')
            result += "&amp;";
        else if (ch == '>')
            result += escapeGt(inBlock, prevCh);
        else
            result += ch;

        prevCh = ch;
    }
    return result;
}

QString escapeText(const QString& s)
{
    if (s.length() < 12) {
        return escapeAllOrBlock(s, false);
    } else {
        QString result;
        const int portion = 512;
        int rest = s.length();
        int i = 0;
        while (rest > 0) {
            int len = rest > portion ? portion : rest;
            result += escapeAllOrBlock(s.mid(i, len), true);
            i += portion;
            rest -= len;
        }
        return result;
    }
}

QString escapeAttr(const QString& s)
{
    QString result;
    QChar prevCh;

    for (int i = 0; i < s.length(); i++) {
        auto ch = s[i];

        if (ch == '<')
            result += "&lt;";
        else if (ch == '&')
            result += "&amp;";
        else if (ch == '"')
            result += "&quot;";
        else
            result += ch;

        prevCh = ch;
    }
    return result;
}

using NamespaceUri = String;
using Prefix = String;

class TransformationProcess {
public:
    TransformationProcess();

    QByteArray transform(const QByteArray& doc);

private:
    const Prefix& getAutoNsPrefix(NamespaceUri ns);
    void processNode();
    void processElement();
    void processAttrs();
    void onElementStart();
    void onElementEnd();

    xmlTextReaderPtr reader;
    std::shared_ptr<XML::Writer> writer;
    int nsCounter;
    using NsMapping = std::unordered_map<NamespaceUri, Prefix>;
    std::vector<NsMapping> nsMappingStack;
};

TransformationProcess::TransformationProcess()
    : reader()
    , nsCounter(1)
{
}

struct ParsedName {
    QString prefix;
    QString localName;
};

ParsedName parseFullName(const QString& fullName)
{
    auto parts = fullName.split(":");
    ParsedName result;
    switch (parts.length()) {
        case 1:
            result.localName = fullName;
            break;
        case 2:
            result.prefix = parts[0];
            result.localName = parts[1];
            break;
        default:
            throw Core::Exception(Core::StdError::InternalError, "<e35691e0> Invalid fullname format");
    }
    return result;
}

int getNsPrefixNumber(const QString& ns)
{
    static const QRegularExpression re("^ns(\\d+)$");
    auto m = re.match(ns);
    if (!m.hasMatch())
        throw Core::Exception(Core::StdError::InternalError, "<c953f9c8> Invalid format of numbered namespace prefix");
    bool ok;
    int result = m.captured(1).toInt(&ok);
    if (!ok)
        throw Core::Exception(Core::StdError::InternalError, "<929ad932>");
    return result;
}

bool writerAttrSortFunc(const Writer::Attr& a1, const Writer::Attr& a2)
{
    auto parsed1 = parseFullName(a1.first);
    auto parsed2 = parseFullName(a2.first);

    bool isXmlns1 = parsed1.prefix == "xmlns";
    bool isXmlns2 = parsed2.prefix == "xmlns";

    // xmlns goes first
    if (isXmlns1 && !isXmlns2)
        return true;
    if (!isXmlns1 && isXmlns2)
        return false;

    // xmlns name with smaller number goes first
    if (isXmlns1 && isXmlns2) {
        int number1 = getNsPrefixNumber(parsed1.localName);
        int number2 = getNsPrefixNumber(parsed2.localName);
        return number1 < number2;
    }

    bool hasPrefix1 = !parsed1.prefix.isEmpty();
    bool hasPrefix2 = !parsed2.prefix.isEmpty();

    // attrs with prefix goes first
    if (hasPrefix1 && !hasPrefix2)
        return true;
    if (!hasPrefix1 && hasPrefix2)
        return false;

    // attrs whith prefix sorted alphabetically by prefix
    if (hasPrefix1 && hasPrefix2) {
        return parsed1.prefix < parsed2.prefix;
    }

    // attrs without prefix sorted alphabetically by name
    return parsed1.localName < parsed2.localName;
}

QByteArray TransformationProcess::transform(const QByteArray& doc)
{
    reader = xmlReaderForMemory(doc.data(), doc.size(), "", "UTF-8", 0);
    finalize
    {
        xmlFreeTextReader(reader);
        reader = nullptr;
    };

    QByteArray content;
    QTextStream outStream(&content, QIODevice::WriteOnly);
    writer = std::make_shared<XML::Writer>(outStream, &writerAttrSortFunc);
    auto ret = xmlTextReaderRead(reader);
    while (ret == 1) {
        processNode();
        ret = xmlTextReaderRead(reader);
    }
    return content;
}

const Prefix& TransformationProcess::getAutoNsPrefix(NamespaceUri ns)
{
    for (auto stackIt = nsMappingStack.rbegin(); stackIt != nsMappingStack.rend(); ++stackIt) {
        auto& mapping = *stackIt;
        auto it = mapping.find(ns);
        if (it != mapping.end())
            return it->second;
    }
    auto& stack = nsMappingStack.back();
    return stack.emplace(ns, String(QString("ns%1").arg(nsCounter++))).first->second;
}

void TransformationProcess::processNode()
{
    auto type = xmlTextReaderNodeType(reader);
    auto content = xmlTextReaderConstValue(reader);

    switch (type) {
        case XML_READER_TYPE_ELEMENT:
            processElement();
            break;
        case XML_READER_TYPE_END_ELEMENT:
            writer->writeElementEnd();
            onElementEnd();
            break;
        case XML_READER_TYPE_TEXT: {
            auto escaped = escapeText(QString::fromUtf8(reinterpret_cast<const char*>(content)));
            writer->writeText(escaped);
            break;
        }
        case XML_READER_TYPE_CDATA:
            writer->writeCData(String(content).toQString());
            break;
        case XML_READER_TYPE_SIGNIFICANT_WHITESPACE:
        case XML_READER_TYPE_COMMENT:
        case XML_READER_TYPE_PROCESSING_INSTRUCTION:
            // skip spaces, comments and processing instructions
            break;
        default:
            throw Core::Exception(
                Core::StdError::IllegalArgument, QString("<98ce5ace> Unsupported node type: %1").arg(type));
    }
}

void TransformationProcess::processElement()
{
    onElementStart();

    auto localName = xmlTextReaderConstLocalName(reader);
    auto nsUri = xmlTextReaderConstNamespaceUri(reader);
    auto isEmpty = xmlTextReaderIsEmptyElement(reader) == 1;

    auto prefix = nsUri ? getAutoNsPrefix(nsUri).toQString() : QString();

    writer->writeElementStart(prefix, String(nsUri).toQString(), String(localName).toQString());

    processAttrs();

    if (isEmpty) {
        writer->writeElementEnd();
        onElementEnd();
    }
}

struct AttrRec {
    QString href;
    QString name;
    QString value;
};

bool sortAttrs(const AttrRec& a1, const AttrRec& a2)
{
    if (a1.href.isEmpty() && a2.href.isEmpty()) {
        return a1.name < a2.name;
    }
    if (!a1.href.isEmpty() && !a2.href.isEmpty()) {
        if (a1.href != a2.href) {
            return a1.href < a2.href;
        }
        return a1.name < a2.name;
    }
    return a1.href.isEmpty();
}

void TransformationProcess::processAttrs()
{
    auto node = xmlTextReaderCurrentNode(reader);

    std::vector<AttrRec> attrs;

    auto attr = node->properties;
    while (attr) {
        auto value = attr->ns ? xmlTextReaderGetAttributeNs(reader, attr->name, attr->ns->href)
                              : xmlTextReaderGetAttribute(reader, attr->name);
        finalize { xmlFree(value); };
        attrs.push_back(AttrRec { attr->ns ? String(attr->ns->href).toQString() : QString(),
            String(attr->name).toQString(), escapeAttr(String(value).toQString()) });
        attr = attr->next;
    }

    std::sort(attrs.begin(), attrs.end(), &sortAttrs);

    for (const auto& r : attrs) {

        if (!r.href.isEmpty()) {
            auto nsUri = r.href;
            auto& prefix = getAutoNsPrefix(nsUri);
            writer->writeAttribute(prefix.toQString(), r.href, r.name, r.value);
        } else {
            writer->writeAttribute(QString(), QString(), r.name, r.value);
        }
    }
}

void TransformationProcess::onElementStart() { nsMappingStack.push_back(NsMapping()); }

void TransformationProcess::onElementEnd() { nsMappingStack.pop_back(); }

}

QByteArray Smev3Transform::transform(const TransformInput& input) const
{
    if (input.transformed.isEmpty())
        throw Core::InternalErrorException("<3c30de09> No serialized input for SMEV3 transform");
    return TransformationProcess().transform(input.transformed);
}

}
