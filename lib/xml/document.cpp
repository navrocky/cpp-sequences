#include "document.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

// this header must appears before any other libxml headers due to bug in libxml
#include <libxml/xmlversion.h>

#include <libxml/c14n.h>
#include <libxml/encoding.h>
#include <libxml/parser.h>
#include <libxml/xmlsave.h>
#include <libxml/xpath.h>

#include <libxml/xpathInternals.h>

#include "element.h"

namespace XML {

static QLoggingCategory logger("XML::Document");

static const char* UTF_8_ENCODING = "UTF-8";

namespace Internal {
template <typename Ret, typename T>
Ret blockResultDeducer(nonstd::optional<Ret> (T::*)(xmlNodePtr) const)
{
}
}

template <typename Block, typename Result = decltype(Internal::blockResultDeducer(&Block::operator()))>
nonstd::optional<Result> walkXML(xmlNodePtr node, const Block& block)
{
    auto result = block(node);
    if (result.has_value())
        return result;
    auto elem = xmlFirstElementChild(node);
    while (elem) {
        auto result = walkXML(elem, block);
        if (result.has_value())
            return result;
        elem = xmlNextElementSibling(elem);
    }
    return nonstd::nullopt;
}

Document::Document(xmlDocPtr doc)
    : doc(doc)
{
}

Document::~Document() { xmlFreeDoc(doc); }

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

    return Document(xmlDoc);
}

bool hasIndirectParent(xmlNodePtr node, xmlNodePtr parent)
{
    while (node) {
        if (node == parent)
            return true;
        node = node->parent;
    }
    return false;
}

int isNodeVisible(void* user_data, xmlNodePtr node, xmlNodePtr parent)
{
    xmlNodePtr rootNode = reinterpret_cast<xmlNodePtr>(user_data);
    return node == rootNode || hasIndirectParent(parent, rootNode) ? 1 : 0;
}

QString Document::canonicalize(const Element& element) const
{
    auto xmlOutBuffer = xmlAllocOutputBuffer(nullptr);
    finalize { xmlOutputBufferClose(xmlOutBuffer); };

    if (xmlC14NExecute(doc->doc, &isNodeVisible, element.getNode(), XML_C14N_EXCLUSIVE_1_0, nullptr, 0, xmlOutBuffer)
        < 0)
        throw Core::Exception(Core::StdError::InternalError, "<8c985f37> Canonicalization error");

    xmlOutputBufferFlush(xmlOutBuffer);

    return QString::fromUtf8(
        reinterpret_cast<const char*>(xmlOutputBufferGetContent(xmlOutBuffer)), xmlOutputBufferGetSize(xmlOutBuffer));
}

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

Element Document::getRootElement() const { return Element(xmlDocGetRootElement(doc)); }

nonstd::optional<Element> Document::findElementById(const String& id) const
{
    return walkXML(getRootElement().getNode(), [&](xmlNodePtr node) {
        Element elem(node);
        return elem.getProp("Id") == id ? nonstd::optional<Element>(elem) : nonstd::nullopt;
    });
}

}
