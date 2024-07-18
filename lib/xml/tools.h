#pragma once

#include <optional>

#include <libxml/tree.h>

#include "string.h"

namespace XML {

namespace Internal {
template <typename Ret, typename T>
Ret blockResultDeducer(std::optional<Ret> (T::*)(xmlNodePtr) const)
{
}
}

template <typename Block>
bool walkXML(xmlNodePtr node, const Block& block)
{
    auto result = block(node);
    if (result)
        return true;
    auto elem = node->children;
    while (elem) {
        auto result = walkXML(elem, block);
        if (result)
            return true;
        elem = elem->next;
    }
    return false;
}

template <typename Block, typename Result = decltype(Internal::blockResultDeducer(&Block::operator()))>
std::optional<Result> walkXMLAndReturn(xmlNodePtr node, const Block& block)
{
    std::optional<Result> result;
    walkXML(node, [&block, &result](xmlNodePtr n) {
        auto res = block(n);
        if (res.has_value()) {
            result = std::move(res);
            return true;
        }
        return false;
    });
    return result;
}

struct QualifiedName {
    String prefix;
    String name;

    static QualifiedName parse(const String& qualifiedName);
};

}
