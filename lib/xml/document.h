#pragma once

#include <set>

#include <QByteArray>

#include "element.h"

typedef struct _xmlDoc xmlDoc;
typedef xmlDoc* xmlDocPtr;

namespace XML {

class Document {
public:
    using Prefixes = std::set<String>;

    enum SerializeOptions {
        None = 0,
        SerializeFormatted = 1
    };

    Document(xmlDocPtr doc, bool owns);
    Document(Document&& other);
    ~Document();

    static Document readFromByteArray(const QByteArray& xml);
    static Document create(const String& version = "1.0");

//    QString canonicalize(const Element& element, const Prefixes& prefixes = Prefixes()) const;
//    static QString canonicalizeDetached(const Element& element, const Prefixes& prefixes = Prefixes());

    QByteArray toByteArray(SerializeOptions opts = None) const;

    void dump();

    xmlDocPtr xmlDoc() const { return doc; }

    Element getRootElement() const;
    void setRootElement(Element&& e);

    Element findElementById(const String& id) const;

    Element createElementNS(const String& namespaceURI, const String& qualifiedName) const;
    Element createElement(const String& tagName, const Namespace& ns = Namespace()) const;
    Element createTextNode(const String& data) const;

private:
    Q_DISABLE_COPY(Document)

    Document() = default;

    xmlDocPtr doc;
    bool owns;
};

}
