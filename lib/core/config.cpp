#include "config.h"

#include "exception.h"
#include "optional.hpp"

namespace Core {

ConfigNode::ConfigNode(const QVariant& n, const QStringList& path)
    : node(n)
    , path(path)
{
}

bool ConfigNode::isNull() const { return node.isNull(); }

ConfigNode ConfigNode::follow(const QString& path) const
{
    QVariant curNode = node;
    auto curPath = this->path;
    const auto& splittedPath = path.split(".");
    for (const auto& n : splittedPath) {
        curPath << n;
        switch (curNode.type()) {
            case QVariant::Map:
                curNode = curNode.toMap()[n];
                break;
            case QVariant::List: {
                bool ok;
                curNode = curNode.toList()[n.toInt(&ok)];
                if (!ok)
                    throw IllegalArgumentException(
                        QString("<8a4424db> Cannot follow into list because path step is not an index: path=%1")
                            .arg(curPath.join(".")));
                break;
            }
            case QVariant::Invalid:
                if (!curNode.isNull())
                    throw IllegalArgumentException(
                        QString("<64443791> Cannot follow into invalid node by path: %1").arg(curPath.join(".")));
                break;
            default:
                throw IllegalArgumentException(QString("<6c589f28> Cannot follow into \"%1\" by path: %2")
                                                   .arg(curNode.typeName(), curPath.join(".")));
        }
    }
    return ConfigNode(curNode, curPath);
}

template <typename T>
nonstd::optional<T> optVal(const QVariant& v, const QString& typeName, const QStringList& path)
{
    if (v.isNull())
        return nonstd::nullopt;
    if (!v.canConvert<T>())
        throw IllegalArgumentException(
            QString("<a2d214af> Expected %1 value by path: %2").arg(typeName, path.join(".")));
    return v.value<T>();
}

template <typename T>
T reqVal(const QVariant& v, const QString& typeName, const QStringList& path)
{
    auto val = optVal<T>(v, typeName, path);
    if (val.has_value())
        return val.value();
    else
        throw ArgumentRequiredException(
            QString("<75265a35> Require %1 value by path: %2").arg(typeName, path.join(".")));
}

QString ConfigNode::optStr() const { return optVal<QString>(node, "string", path).value_or(QString()); }

QString ConfigNode::reqStr() const { return reqVal<QString>(node, "string", path); }

QList<ConfigNode> varListToNodes(const QList<QVariant>& list, const QStringList& path)
{
    QList<ConfigNode> result;
    for (int i = 0; i < list.size(); i++) {
        auto newPath = path;
        newPath << QString::number(i);
        result.append(ConfigNode(list[i], newPath));
    }
    return result;
}

const QList<ConfigNode> ConfigNode::optList() const
{
    const auto& optList = optVal<QList<QVariant>>(node, "list", path);
    if (!optList.has_value())
        return QList<ConfigNode>();
    return varListToNodes(optList.value(), path);
}

const QList<ConfigNode> ConfigNode::reqList() const
{
    return varListToNodes(reqVal<QList<QVariant>>(node, "list", path), path);
}

}
