#include "yaml_tools.h"

#include <QVariant>

#include <lib/core/exception.h>

namespace Core {

QMap<QString, QVariant> convertMap(const YAML::Node& node)
{
    QMap<QString, QVariant> result;
    for (auto it = node.begin(); it != node.end(); ++it) {
        auto key = QString::fromStdString(it->first.as<std::string>());
        QVariant value = convertYamlNodeToQVariant(it->second);
        result[key] = value;
    }
    return result;
}

QList<QVariant> convertSequence(const YAML::Node& node)
{
    QList<QVariant> result;
    for (auto i = 0u; i < node.size(); i++) {
        auto n = node[i];
        result.push_back(convertYamlNodeToQVariant(n));
    }
    return result;
}

QVariant convertScalar(const YAML::Node& node)
{
    std::string s;
    if (YAML::convert<std::string>::decode(node, s)) {
        return QString::fromStdString(s);
    } else {
        throw Core::IllegalArgumentException("<cb71f574> Unknown scalar node type");
    }
}

QVariant convertYamlNodeToQVariant(const YAML::Node& node)
{
    if (node.IsMap()) {
        return convertMap(node);
    } else if (node.IsSequence()) {
        return convertSequence(node);
    } else if (node.IsScalar()) {
        return convertScalar(node);
    } else if (node.IsNull()) {
        return QVariant();
    } else {
        throw Core::InternalErrorException("<cbe5c6e1>");
    }
}

}
