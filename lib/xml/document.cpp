#include "document.h"

#include <QLoggingCategory>

// this header must appears before any other libxml headers due to bug in libxml
#include <libxml/xmlversion.h>

#include <libxml/c14n.h>
#include <libxml/encoding.h>
#include <libxml/parser.h>
#include <libxml/xmlsave.h>
#include <libxml/xpath.h>
#include <libxml/xpathInternals.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include "element.h"
#include "tools.h"

namespace XML {

static QLoggingCategory logger("XML::Document");

static const char* UTF_8_ENCODING = "UTF-8";

Document::Document(xmlDocPtr doc, bool owns)
    : doc(doc)
    , owns(owns)
{
}

Document::Document(Document&& other)
    : doc(other.doc)
    , owns(other.owns)
{
    other.doc = nullptr;
    other.owns = false;
}

Document::~Document()
{
    if (doc && owns)
        xmlFreeDoc(doc);
}

Document Document::readFromByteArray(const QByteArray& xml)
{
    auto ctx = xmlNewParserCtxt();
    finalize { xmlFreeParserCtxt(ctx); };

    auto xmlDoc = xmlCtxtReadMemory(
        ctx, xml.data(), xml.size(), nullptr, UTF_8_ENCODING, XML_PARSE_NOERROR | XML_PARSE_NOWARNING);
    if (!xmlDoc) {
        auto error = xmlCtxtGetLastError(ctx);
        throw Core::Exception(
            Core::StdError::InternalError, QString("<00a18753> XML parse error: %1").arg(error->message));
    }

    return Document(xmlDoc, true);
}

Document Document::create(const String& version) { return Document(xmlNewDoc(version), true); }

//bool hasIndirectParent(xmlNodePtr node, xmlNodePtr parent)
//{
//    while (node) {
//        if (node == parent)
//            return true;
//        node = node->parent;
//    }
//    return false;
//}

//int isNodeVisible(void* user_data, xmlNodePtr node, xmlNodePtr parent)
//{
//    xmlNodePtr rootNode = reinterpret_cast<xmlNodePtr>(user_data);
//    return node == rootNode || hasIndirectParent(parent, rootNode) ? 1 : 0;
//}

//QString Document::canonicalize(const Element& element, const Prefixes& prefixes) const
//{
//    auto xmlOutBuffer = xmlAllocOutputBuffer(nullptr);
//    finalize { xmlOutputBufferClose(xmlOutBuffer); };

//    auto node = element.getNode();

//    std::vector<xmlChar*> pv(prefixes.size(), nullptr);
//    int i = 0;
//    for (const auto& p : prefixes) {
//        pv[i++] = (xmlChar*)(const xmlChar*)p;
//    }

//    if (xmlC14NExecute(doc->doc, &isNodeVisible, node, XML_C14N_EXCLUSIVE_1_0, pv.data(), 0, xmlOutBuffer) < 0)
//        throw Core::Exception(Core::StdError::InternalError, "<8c985f37> Canonicalization error");

//    xmlOutputBufferFlush(xmlOutBuffer);

//    return QString::fromUtf8(
//        reinterpret_cast<const char*>(xmlOutputBufferGetContent(xmlOutBuffer)), xmlOutputBufferGetSize(xmlOutBuffer));
//}

//QString Document::canonicalizeDetached(const Element& element, const Prefixes& prefixes)
//{
//    auto doc = XML::Document::create();
//    doc.setRootElement(element.clone());
//    return doc.canonicalize(doc.getRootElement(), prefixes);
//}

QByteArray Document::toByteArray(SerializeOptions opts) const
{
    auto xmlBuf = xmlBufferCreate();
    finalize { xmlBufferFree(xmlBuf); };

    int saveOpts = 0;
    if (opts & SerializeFormatted)
        saveOpts |= XML_SAVE_FORMAT;

    auto ctx = xmlSaveToBuffer(xmlBuf, UTF_8_ENCODING, saveOpts);

    auto bytesWritten = xmlSaveDoc(ctx, doc->doc);
    if (bytesWritten < 0)
        throw Core::Exception(Core::StdError::InternalError, QString("<2e60ee71> XML serialization error"));

    if (!xmlSaveClose(ctx))
        throw Core::Exception(Core::StdError::InternalError, QString("<3b5e84b9> XML serialization close error"));

    return QByteArray(reinterpret_cast<const char*>(xmlBuf->content), xmlBuf->use);
}

void Document::dump()
{
    auto ba = toByteArray();
    qCInfo(logger) << ba.data();
}

Element Document::getRootElement() const { return Element(xmlDocGetRootElement(doc), false); }

void Document::setRootElement(Element&& e) { xmlDocSetRootElement(doc, e.takeNode()); }

Element Document::findElementById(const String& id) const
{
    auto res = walkXMLAndReturn(getRootElement().getNode(), [&](xmlNodePtr node) {
        Element elem(node, false);
        return elem.getAttr("Id") == id ? nonstd::optional<Element>(std::move(elem)) : nonstd::nullopt;
    });
    return res.has_value() ? std::move(res.value()) : Element();
}

Element Document::createElementNS(const String& namespaceURI, const String& qualifiedName) const
{
    auto parsedName = QualifiedName::parse(qualifiedName);
    if (parsedName.prefix.isNull())
        throw Core::IllegalArgumentException("<159257ba> Qualified name does not contains NS prefix");
    auto elem = Element(xmlNewDocNode(doc, nullptr, qualifiedName, nullptr), true);
    xmlNewNs(elem.getNode(), namespaceURI, parsedName.prefix);
    return elem;
}

Element Document::createElement(const String& tagName, const Namespace& ns) const
{
    return Element(xmlNewDocNode(doc, ns.getNs(), tagName, nullptr), true);
}

Element Document::createTextNode(const String& data) const { return Element(xmlNewDocText(doc, data), true); }

}
