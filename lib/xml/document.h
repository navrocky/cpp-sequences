#pragma once

#include <lib/core/optional.hpp>

#include <QByteArray>
#include <QList>

#include "element.h"

typedef struct _xmlDoc xmlDoc;
typedef xmlDoc* xmlDocPtr;

namespace XML {

class Document {
public:
    enum SerializeOptions {
        None = 0,
        SerializeFormatted = 1
    };

    Document(xmlDocPtr doc);
    ~Document();

    static Document readFromByteArray(const QByteArray& xml);

    QString canonicalize(const Element& element) const;

    QByteArray toByteArray(SerializeOptions opts = None) const;

    void dump();

    xmlDocPtr xmlDoc() const { return doc; }

    Element getRootElement() const;

    nonstd::optional<Element> findElementById(const String& id) const;

private:
    Document() = default;

    xmlDocPtr doc;
};

}
