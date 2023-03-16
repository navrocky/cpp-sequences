#pragma once

#include "string.h"

typedef struct _xmlNode xmlNode;
typedef xmlNode *xmlNodePtr;

namespace XML {

class Element {
public:
    Element(xmlNodePtr node);

    xmlNodePtr getNode() const { return node; }

    String getProp(const String& name) const;

    String getName() const;

private:
    xmlNodePtr node;
};

}
