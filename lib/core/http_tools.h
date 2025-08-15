#pragma once

#include <QString>

namespace Core {

// Convert HTTP route definition string "/my/path/{id}/**" to regexp string
QString convertRouteToRx(const QString& route);

// Joins two paths with "/"
QString joinPath(const QString& left, const QString& right);

// Ограничение отображаемой строки, используется в логах
QString limitStr(const QString& s, int limit = 2000);

}
