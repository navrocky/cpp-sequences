#include "element.h"

#include <libxml/tree.h>
#include <libxml/xmlsave.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include "tools.h"

namespace XML {

Element::Element()
    : node(nullptr)
    , owns(false)
{
}

Element::Element(xmlNodePtr node, bool owns)
    : node(node)
    , owns(owns)
{
}

Element::Element(Element&& e)
    : node(e.node)
    , owns(e.owns)
{
    e.clear();
}

Element::~Element()
{
    if (owns && node)
        xmlFreeNode(node);
}

xmlNodePtr Element::takeNode()
{
    auto result = node;
    clear();
    return result;
}

xmlDocPtr Element::getDocument() const { return node->doc; }

String Element::getAttr(const String& name) const { return String(xmlGetProp(node, name), true); }

String Element::requireAttr(const String& name) const
{
    auto value = getAttr(name);
    if (value.isNull())
        throw Core::ArgumentRequiredException(
            QString("<cd565f8b> Require attribute \"%1\" in node \"%2\"").arg(name.toQString(), getName().toQString()));
    return value;
}

bool Element::isText() const { return xmlNodeIsText(node) == 1; }

String Element::getText() const { return String(xmlNodeGetContent(node), true); }

String Element::requireText() const
{
    if (!isText())
        throw Core::IllegalArgumentException(QString("<d918b908> Node \"%1\" is not text)").arg(getName().toQString()));
    return getText();
}

String Element::getName() const { return String(node->name, false); }

void Element::setAttr(const String& name, const String& value)
{
    if (!xmlNewProp(node, name, value))
        throw Core::InternalErrorException("<52fdbcab>");
}

void Element::appendChild(Element&& child)
{
    if (!node)
        throw Core::InternalErrorException("<d6ae1cc4> Element is null");
    if (!xmlAddChild(node, child.getNode()))
        throw Core::InternalErrorException("<c40320c0>");
    child.clear();
}

void Element::operator=(Element&& other)
{
    node = other.node;
    owns = other.owns;
    other.clear();
}

QByteArray Element::toByteArray() const
{
    auto xmlBuf = xmlBufferCreate();
    finalize { xmlBufferFree(xmlBuf); };

    int saveOpts = 0;
    auto ctx = xmlSaveToBuffer(xmlBuf, "UTF-8", saveOpts);

    auto bytesWritten = xmlSaveTree(ctx, node);
    if (bytesWritten < 0)
        throw Core::InternalErrorException(QString("<70eb926d> XML serialization error"));

    if (!xmlSaveClose(ctx))
        throw Core::InternalErrorException(QString("<9b58b195> XML serialization close error"));

    return QByteArray(reinterpret_cast<const char*>(xmlBuf->content), xmlBuf->use);
}

Element Element::clone() const { return Element(xmlCopyNode(node, true), true); }

String Element::getNsPrefix() const { return node->nsDef ? String(node->nsDef->prefix) : String(); }

Namespace Element::findNs(const String& prefix) const
{
    if (String(node->ns->prefix) == prefix)
        return Namespace(node->ns, false);
    if (String(node->nsDef->prefix) == prefix)
        return Namespace(node->nsDef, false);
    Element parent = getParent();
    if (!parent.isNull()) {
        auto ns = parent.findNs(prefix);
        if (!ns.isNull())
            return ns;
    }
    return Namespace();
}

Element Element::getParent() const { return Element(node->parent, false); }

std::set<String> Element::collectUsedNsPrefixes() const
{
    std::set<String> result;
    walkXML(node, [&](xmlNodePtr node) {
        if (node->ns && node->ns->prefix) {
            result.insert(node->ns->prefix);
        }
        if (node->nsDef && node->nsDef->prefix) {
            result.insert(node->nsDef->prefix);
        }
        return false;
    });
    return result;
}

void Element::clear()
{
    node = nullptr;
    owns = false;
}

}
