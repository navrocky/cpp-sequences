#include "writer.h"

#include <lib/core/exception.h>

namespace XML {

Writer::Writer(QTextStream& stream, const AttrSortFunc& attrSortFunc)
    : stream(stream)
    , elementOpened(false)
    , attrSortFunc(attrSortFunc)
{
}

void Writer::writeElementStart(const QString& prefix, const QString& nsUri, const QString& name)
{
    closeStartElement(false);
    stream << "<";
    auto fullName = getFullName(prefix, name);
    stream << fullName;

    elementsStack.push_back(Element { fullName });

    tryWriteNs(prefix, nsUri);

    elementOpened = true;
}

void Writer::writeElementEnd()
{
    if (elementsStack.empty())
        throw Core::Exception(Core::StdError::InternalError, "<a0dfeb9d> There is no started elements");
    closeStartElement(false);
    auto element = elementsStack.back();
    elementsStack.pop_back();
    stream << "</" << element.fullName << ">";
}

void Writer::writeAttribute(const QString& prefix, const QString& nsUri, const QString& name, const QString& value)
{
    if (!elementOpened)
        throw Core::Exception(Core::StdError::InternalError, "<731d14d3> Cannot write attribute outside element start");

    attrs.push_back(Attr(getFullName(prefix, name), value));

    tryWriteNs(prefix, nsUri);
}

void Writer::writeText(const QString& text)
{
    closeStartElement(false);
    stream << text;
}

void Writer::writeCData(const QString& data)
{
    closeStartElement(false);
    stream << "<![CDATA[" << data << "]]>";
}

void Writer::closeStartElement(bool closed)
{
    if (!elementOpened)
        return;
    flushAttrs();
    if (closed) {
        stream << "/";
        elementsStack.pop_back();
    }
    stream << ">";
    elementOpened = false;
}

void Writer::flushAttrs()
{
    if (attrSortFunc)
        std::sort(attrs.begin(), attrs.end(), attrSortFunc);
    for (const auto& pair : attrs) {
        stream << " " << pair.first << "=\"" << pair.second << "\"";
    }
    attrs.clear();
}

QString Writer::getFullName(const QString& prefix, const QString& name)
{
    return prefix.isEmpty() ? name : prefix + ":" + name;
}

bool Writer::isNsRegistered(const QString& prefix, const QString& uri)
{
    if (elementsStack.empty())
        return false;

    for (auto it = elementsStack.rbegin(); it != elementsStack.rend(); ++it) {
        auto& element = *it;
        auto nsIt = std::find_if(
            element.namespaces.begin(), element.namespaces.end(), [&](const auto& ns) { return ns.prefix == prefix; });
        if (nsIt != element.namespaces.end())
            return true;
    }
    return false;
}

void Writer::tryWriteNs(const QString& prefix, const QString& uri)
{
    if (prefix.isEmpty()) {
        if (!uri.isEmpty())
            attrs.push_back(Attr("xmlns", uri));
    } else {
        if (isNsRegistered(prefix, uri))
            return;
        attrs.push_back(Attr(getFullName("xmlns", prefix), uri));
        auto& element = elementsStack.back();
        element.namespaces.push_back(Namespace { prefix, uri });
    }
}

}
