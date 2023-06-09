#include "c14n_transform.h"

// this header must appears before any other libxml headers due to bug in libxml
#include <libxml/xmlversion.h>

#include <libxml/c14n.h>
#include <libxml/tree.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

namespace XML {

bool hasIndirectParent(xmlNodePtr node, xmlNodePtr parent)
{
    while (node) {
        if (node == parent)
            return true;
        node = node->parent;
    }
    return false;
}

int isNodeVisible(void* user_data, xmlNodePtr node, xmlNodePtr parent)
{
    xmlNodePtr rootNode = reinterpret_cast<xmlNodePtr>(user_data);
    return node == rootNode || hasIndirectParent(parent, rootNode) ? 1 : 0;
}

QByteArray C14NTransform::transform(const TransformInput& input) const
{
    auto prefixes = input.element.collectUsedNsPrefixes();

    auto xmlOutBuffer = xmlAllocOutputBuffer(nullptr);
    finalize { xmlOutputBufferClose(xmlOutBuffer); };

    auto node = input.element.getNode();

    std::vector<xmlChar*> pv(prefixes.size() + 1, nullptr);
    int i = 0;
    for (const auto& p : prefixes) {
        pv[i++] = (xmlChar*)(const xmlChar*)p;
    }

    if (xmlC14NExecute(
            input.document.xmlDoc(), &isNodeVisible, node, XML_C14N_EXCLUSIVE_1_0, pv.data(), 0, xmlOutBuffer)
        < 0)
        throw Core::Exception(Core::StdError::InternalError, "<8c985f37> Canonicalization error");

    xmlOutputBufferFlush(xmlOutBuffer);

    return QByteArray(
        reinterpret_cast<const char*>(xmlOutputBufferGetContent(xmlOutBuffer)), xmlOutputBufferGetSize(xmlOutBuffer));
}

}
