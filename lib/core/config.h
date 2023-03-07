#pragma once

#include <QMap>
#include <QString>
#include <QVariant>

namespace Core {

using Config = QMap<QString, QVariant>;

QString optionalString(const Config& conf, const QString& name);
QString requireString(const Config& conf, const QString& name);

}
