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
