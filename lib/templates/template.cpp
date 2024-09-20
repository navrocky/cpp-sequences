#include "template.h"

#include <lib/3rdparty/libmstch/include/mstch/mstch.hpp>
#include <lib/core/exception.h>
namespace Templates {

namespace {
mstch::map convertVars(const QVariantMap& vars)
{
    mstch::map m;
    for (auto it = vars.begin(); it != vars.end(); ++it) {
        auto k = it.key().toStdString();
        auto v = it.value();
        switch (v.type()) {
            case QVariant::Bool:
                m[k] = v.toBool();
                break;
            case QVariant::Int:
                m[k] = (long long)v.toInt();
                break;
            case QVariant::String:
                m[k] = v.toString().toStdString();
                break;
            case QVariant::Map:
                m[k] = convertVars(v.toMap());
                break;
            default:
                throw Core::IllegalArgumentException(QString("<8a77ad87> Unsupported variant type: %1").arg(v.type()));
        }
    }
    return m;
}
}

QString renderTemplate(const QString& s, const QVariantMap& vars)
{
    auto m = convertVars(vars);
    auto result = mstch::render(s.toStdString(), m);
    return QString::fromStdString(result);
}

}
