#include "qvariant_walker.h"

#include <QMetaEnum>

#include "exception.h"

namespace Core {

WalkError::WalkError(const QString& message, const QString& path)
    : IllegalArgumentException(QString("%1: path=%2").arg(message, path))
{
}

QVariantWalker::QVariantWalker(const QVariant& v, const QString& basePath)
    : v(v)
    , basePath(basePath)
{
}

QVariantWalker QVariantWalker::walk(const QString& path) const
{
    auto splittedPath = path.split(".");
    QVariant cur = v;
    auto curPath = basePath;
    for (const auto& p : std::as_const(splittedPath)) {
        curPath = joinPath(curPath, p);
        switch (cur.type()) {
            case QVariant::Map: {
                return QVariantWalker(cur.toMap()[p], curPath);
            }
            case QVariant::List: {
                bool ok;
                auto i = p.toInt(&ok);
                if (!ok)
                    throw WalkError("<ab179327> Path index as integer expected", curPath);
                auto list = cur.toList();
                if (i < 0 || i >= list.size())
                    return QVariantWalker(QVariant(), curPath);
                return QVariantWalker(cur.toList()[i], curPath);
            }
            default: {
                throw WalkError(QString("<1ca056be> Cannot walk. Wrong value type: %1").arg(cur.type()), curPath);
            }
        }
    }
    return QVariantWalker(cur, curPath);
}

QVariantList QVariantWalker::asList() const
{
    if (v.type() != QVariant::List)
        throw WalkError("<f69ae8df> List expected", basePath);
    return v.toList();
}

QVariantList QVariantWalker::asOptionalList() const
{
    if (v.isNull())
        return QVariantList();
    return asList();
}

QVariantMap QVariantWalker::asMap() const
{
    if (v.type() != QVariant::Map)
        throw WalkError("<3c28d2ea> Object expected", basePath);
    return v.toMap();
}

QString QVariantWalker::joinPath(const QString& left, const QString& right) const
{
    return left.endsWith(".") || right.startsWith(".") || left.isEmpty() ? left + right : left + "." + right;
}

template <>
bool qVariantAs<bool>(const QVariant& v)
{
    if (v.type() != QVariant::Bool)
        throw IllegalArgumentException("<0406d673> Boolean expected");
    return v.toBool();
}

template <>
QString qVariantAs<QString>(const QVariant& v)
{
    if (v.type() != QVariant::String)
        throw IllegalArgumentException("<ff7231f3> String expected");
    return v.toString();
}

template <>
uint32_t qVariantAs<uint32_t>(const QVariant& v)
{
    bool ok;
    auto res = v.toUInt(&ok);
    if (!ok)
        throw IllegalArgumentException("<fe38d766> Unsigned integer expected");
    return res;
}

template <>
QVariant qVariantAs<QVariant>(const QVariant& v)
{
    return v;
}

template <>
QVariantMap qVariantAs<QVariantMap>(const QVariant& v)
{
    if (v.type() != QVariant::Map)
        throw IllegalArgumentException("<12415785> Variant map expected");
    return v.toMap();
}

template <>
int32_t qVariantAs<int32_t>(const QVariant& v)
{
    bool ok;
    auto res = v.toInt(&ok);
    if (!ok)
        throw IllegalArgumentException("<4b25ae9d> Signed integer expected");
    return res;
}

}
