#pragma once

#include <vector>

#include <QString>

using Id = QString;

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
    int from = paging.from;
    int limit = paging.limit != -1 ? paging.limit : v.size();
    int to = from + limit;
    if (to > v.size())
        to = v.size();
    if (from >= to)
        return std::vector<T>();
    std::vector<T> result(to - from);
    std::copy(v.begin() + from, v.begin() + to, result.begin());
    return result;
}
