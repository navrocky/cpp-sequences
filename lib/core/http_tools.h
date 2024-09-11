#pragma once

#include <QString>

namespace Core {

// Convert HTTP route definition string "/my/path/{id}/**" to regexp string
QString convertRouteToRx(const QString& route);

}
