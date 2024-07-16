#pragma once

#include <QByteArray>
#include <QString>

#include <vector>

#include <lib/core/optional.hpp>
#include <lib/core/types.h>
#include <lib/db/connection.h>

QString getResourceFilePath(const QString& name);
QByteArray readResource(const QString& name);

void writeFile(const QString& name, const QByteArray& data);

class ToStdStringMarker { };

inline ToStdStringMarker toStdString() { return ToStdStringMarker(); }

inline std::string operator>>(const QByteArray& ba, const ToStdStringMarker& marker)
{
    return std::string(ba.data(), ba.size());
}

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

#ifdef USE_SQL_STORAGE
DB::ConnectionPtr createTestSqlConnection();
#endif
