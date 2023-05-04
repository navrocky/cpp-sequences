#pragma once

#include <libxml/tree.h>

#include <lib/core/optional.hpp>

#include "string.h"

namespace XML {

namespace Internal {
template <typename Ret, typename T>
Ret blockResultDeducer(nonstd::optional<Ret> (T::*)(xmlNodePtr) const)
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
//template <typename Block>
//bool walkXML(xmlNodePtr node, const Block& block)
//{
//    auto result = block(node);
//    if (result)
//        return true;
//    auto elem = xmlFirstElementChild(node);
//    while (elem) {
//        auto result = walkXML(elem, block);
//        if (result)
//            return true;
//        elem = xmlNextElementSibling(elem);
//    }
//    return false;
//}

template <typename Block, typename Result = decltype(Internal::blockResultDeducer(&Block::operator()))>
nonstd::optional<Result> walkXMLAndReturn(xmlNodePtr node, const Block& block)
{
    nonstd::optional<Result> result;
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
