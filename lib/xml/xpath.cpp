#include "xpath.h"
#include "libxml/xpathInternals.h"

#include <libxml/xpath.h>

#include <lib/core/exception.h>

namespace XML {

XPath::XPath(const Document& document)
    : XPath(document.xmlDoc())
{
}

XPath::XPath(xmlDocPtr document)
{
    ctx = xmlXPathNewContext(document);
    if (!ctx)
        throw Core::InternalErrorException("<1f8a5615> Cannot create XPath context");
}

XPath::~XPath() { xmlXPathFreeContext(ctx); }

void XPath::setContextNode(const Element& node)
{
    if (xmlXPathSetContextNode(node.getNode(), ctx) != 0)
        throw Core::InternalErrorException("<6b8e0fdb>");
}

void XPath::registerNS(const String& prefix, const String& namespaceURI)
{
    if (xmlXPathRegisterNs(ctx, prefix, namespaceURI) != 0)
        throw Core::InternalErrorException("<1c33c6eb>");
}

XPathObj XPath::evaluate(const String& xpath)
{
    auto xPathObj = xmlXPathEvalExpression(xpath, ctx);
    if (!xPathObj)
        throw Core::InternalErrorException(QString("<c32ae6f3> Error of evaluating XPath: %1. Error: %2")
                                               .arg(xpath.toQString(), ctx->lastError.message));
    return XPathObj(xpath, xPathObj);
}

XPathObj::XPathObj(const String& expression, xmlXPathObjectPtr obj)
    : expression(expression)
    , obj(obj)
{
}

XPathObj::XPathObj(XPathObj&& other)
    : expression(std::move(other.expression))
    , obj(other.obj)
{
    other.obj = nullptr;
    other.expression = String();
}

XPathObj::~XPathObj()
{
    if (obj)
        xmlXPathFreeObject(obj);
}

XPathObj::Type XPathObj::getType() const
{
    switch (obj->type) {
        case XPATH_NODESET:
            return Type::Nodeset;
        case XPATH_NUMBER:
            return Type::Number;
        case XPATH_BOOLEAN:
            return Type::Boolean;
        case XPATH_STRING:
            return Type::String;
        default:
            throw Core::InternalErrorException(QString("<07c5da00> Unsupported XPath object type: %1").arg(obj->type));
    }
}

std::vector<Element> XPathObj::asNodeSet() const
{
    if (obj->type != XPATH_NODESET)
        throw Core::InternalErrorException("<fe8b4675> Object is not nodeset");
    std::vector<Element> result;
    for (int i = 0; i < obj->nodesetval->nodeNr; i++) {
        auto n = obj->nodesetval->nodeTab[i];
        result.push_back(Element(n, false));
    }
    return result;
}

Element XPathObj::asSingleNode() const
{
    auto nodes = asNodeSet();
    if (nodes.size() == 0)
        throw Core::IllegalArgumentException(
            QString("<832750b1> No node found for XPath: %1").arg(expression.toQString()));
    if (nodes.size() > 1)
        throw Core::IllegalArgumentException(
            QString("<a76a12d8> Only one node expected for XPath: %1").arg(expression.toQString()));
    return std::move(nodes.front());
}

}
