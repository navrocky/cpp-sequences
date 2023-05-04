#pragma once

#include <vector>

#include "document.h"

typedef struct _xmlXPathContext xmlXPathContext;
typedef xmlXPathContext* xmlXPathContextPtr;
typedef struct _xmlXPathObject xmlXPathObject;
typedef xmlXPathObject* xmlXPathObjectPtr;

namespace XML {

class XPathObj {
public:
    enum class Type {
        Nodeset,
        Boolean,
        Number,
        String
    };

    XPathObj(const String& expression, xmlXPathObjectPtr obj);
    XPathObj(XPathObj&& obj);
    ~XPathObj();

    Type getType() const;

    std::vector<Element> asNodeSet() const;
    Element asSingleNode() const;

private:
    void operator=(XPathObj&& other) = delete;

    Q_DISABLE_COPY(XPathObj)

    String expression;
    xmlXPathObjectPtr obj;
};

class XPath {
public:
    XPath(const Document& document);
    XPath(xmlDocPtr document);
    ~XPath();

    void setContextNode(const Element& node);
    void registerNS(const String& prefix, const String& namespaceURI);

    XPathObj evaluate(const String& xpath);

private:
    Q_DISABLE_COPY_MOVE(XPath)

    xmlXPathContextPtr ctx;
};

}
