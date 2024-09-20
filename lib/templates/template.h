#pragma once

#include <QString>
#include <QVariantMap>

namespace Templates {

// Рендерит шаблон в синтаксисе mustaches https://mustache.github.io/
QString renderTemplate(const QString& s, const QVariantMap& vars);

}
