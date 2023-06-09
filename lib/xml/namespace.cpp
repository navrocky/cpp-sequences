#include "namespace.h"

#include <libxml/tree.h>

namespace XML {

Namespace::Namespace()
    : ns()
    , owns(false)
{
}

Namespace::Namespace(xmlNsPtr ns, bool owns)
    : ns(ns)
    , owns(owns)
{
}

Namespace::Namespace(Namespace&& other)
    : ns(other.ns)
    , owns(other.owns)
{
    other.ns = nullptr;
    other.owns = false;
}

Namespace::~Namespace()
{
    if (ns && owns)
        xmlFreeNs(ns);
}

String Namespace::getPrefix() const { return ns->prefix; }

String Namespace::getHRef() const { return ns->href; }

}
