#pragma once

#include <vector>

#include "json_tools.h"

struct Paging {
    int from = 0;
    int limit = -1;
};

template <typename T>
struct PaginatedResult {
    size_t total = 0;
    std::vector<T> items;
};

template <typename T>
std::vector<T> getPage(const std::vector<T>& v, const Paging& paging)
{
    size_t from = paging.from;
    int limit = paging.limit != -1 ? paging.limit : v.size();
    size_t to = from + limit;
    if (to > v.size())
        to = v.size();
    if (from >= to)
        return std::vector<T>();
    std::vector<T> result(to - from);
    std::copy(v.begin() + from, v.begin() + to, result.begin());
    return result;
}

template <typename T>
QJsonValue operator>>(const PaginatedResult<T>& result, const ToJsonMarker&)
{
    QJsonObject o;
    o["total"] = (qint64)result.total;
    o["items"] = result.items >> toJson();
    return o;
}
