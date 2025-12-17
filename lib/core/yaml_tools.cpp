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

YAML::Node convertQVariantToYamlNode(const QVariant& node);

YAML::Node convertMapToYaml(const QVariantMap& map)
{
    YAML::Node node(YAML::NodeType::Map);
    for (const auto& key : map.keys()) {
        const auto& v = map.value(key);
        node[key.toStdString()] = convertQVariantToYamlNode(v);
    }
    return node;
}

YAML::Node convertListToYaml(const QVariantList& list)
{
    YAML::Node node(YAML::NodeType::Sequence);
    for (const auto& v : list) {
        node.push_back(convertQVariantToYamlNode(v));
    }
    return node;
}

YAML::Node convertScalarToYaml(const QVariant& node)
{
    if (node.type() == QVariant::Invalid) {
        return YAML::Node(YAML::NodeType::Undefined);
    } else if (node.type() == QVariant::String) {
        return YAML::Node(node.toString().toStdString());
    } else if (node.type() == QVariant::Int) {
        return YAML::Node(node.toInt());
    } else if (node.type() == QVariant::Bool) {
        return YAML::Node(node.toBool());
    } else {
        throw Core::InternalErrorException(QString("<bf169c91> Unsupported node type: %1").arg(node.type()));
    }
}

YAML::Node convertQVariantToYamlNode(const QVariant& node)
{
    if (node.type() == QVariant::Map) {
        return convertMapToYaml(node.toMap());
    } else if (node.type() == QVariant::List) {
        return convertListToYaml(node.toList());
    } else {
        return convertScalarToYaml(node);
    }
}
}
