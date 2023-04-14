#include "config_loader.h"

#include <QFile>

#include <lib/3rdparty/yaml-cpp/include/yaml-cpp/yaml.h>
#include <lib/core/exception.h>

QVariant convertNode(const YAML::Node& node);

QMap<QString, QVariant> convertMap(const YAML::Node& node)
{
    QMap<QString, QVariant> result;
    for (auto it = node.begin(); it != node.end(); ++it) {
        auto key = QString::fromStdString(it->first.as<std::string>());
        QVariant value = convertNode(it->second);
        result[key] = value;
    }
    return result;
}

QList<QVariant> convertSequence(const YAML::Node& node)
{
    QList<QVariant> result;
    for (auto i = 0u; i < node.size(); i++) {
        auto n = node[i];
        result.push_back(convertNode(n));
    }
    return result;
}

QVariant convertScalar(const YAML::Node& node)
{
    std::string s;
    if (YAML::convert<std::string>::decode(node, s)) {
        // TODO implement string expansion for ENV and VAULT vars. Examples: ${ENV_VAR},
        // ${vault://secret/jigner#user:-admin}
        return QString::fromStdString(s);
    } else {
        throw Core::IllegalArgumentException("<cb71f574> Unknown scalar node type");
    }
}

QVariant convertNode(const YAML::Node& node)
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

Core::Config loadConfig(const QString& fileName)
{
    if (!QFile(fileName).exists())
        throw Core::InternalErrorException(QString("<3a311930> Config file not found: %1").arg(fileName));
    auto config = YAML::LoadFile(fileName.toLocal8Bit().toStdString());
    auto result = convertNode(config);
    if (result.type() != QVariant::Map)
        throw Core::InternalErrorException("<717669a5> Root of config is not an object");
    return result.toMap();
}
