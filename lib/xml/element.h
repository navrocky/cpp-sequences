#pragma once

#include <set>

#include "namespace.h"
#include "string.h"

typedef struct _xmlNode xmlNode;
typedef xmlNode* xmlNodePtr;
typedef struct _xmlDoc xmlDoc;
typedef xmlDoc* xmlDocPtr;

namespace XML {

class Element {
public:
    Element();
    Element(xmlNodePtr node, bool owns);
    Element(Element&&);
    ~Element();

    xmlNodePtr getNode() const { return node; }
    xmlNodePtr takeNode();
    xmlDocPtr getDocument() const;

    String getName() const;

    void setAttr(const String& name, const String& value);
    String getAttr(const String& name) const;
    String requireAttr(const String& name) const;

    bool isText() const;
    String getText() const;
    String requireText() const;

    void appendChild(Element&& child);

    bool isNull() const { return node == nullptr; }

    void operator=(Element&&);

    QByteArray toByteArray() const;

    Element clone() const;

    String getNsPrefix() const;

    Namespace findNs(const String& prefix) const;

    Element getParent() const;

    std::set<String> collectUsedNsPrefixes() const;

private:
    Q_DISABLE_COPY(Element)

    friend class Document;

    void clear();

    xmlNodePtr node;
    bool owns;
};

}
