#pragma once

#include <QString>

using Id = QString;

struct Paging {
    int from = 0;
    int limit = -1;
};
