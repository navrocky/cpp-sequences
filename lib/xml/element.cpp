#include "element.h"

#include <libxml/tree.h>

namespace XML {

Element::Element(xmlNodePtr node)
    : node(node)
{
}

String Element::getProp(const String& name) const { return String(xmlGetProp(node, name), true); }

String Element::getName() const { return String(node->name, false); }

}
