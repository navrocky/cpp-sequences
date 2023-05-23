#include "config_loader.h"

#include <QFile>

#include <lib/core/exception.h>
#include <lib/core/yaml_tools.h>

Core::ConfigNode loadConfig(const Core::ConfigValueProvidersPtr& providers, const QString& fileName)
{
    if (!QFile(fileName).exists())
        throw Core::InternalErrorException(QString("<3a311930> Config file not found: %1").arg(fileName));
    auto config = YAML::LoadFile(fileName.toLocal8Bit().toStdString());
    auto result = Core::convertYamlNodeToQVariant(config);
    if (result.type() != QVariant::Map)
        throw Core::InternalErrorException("<717669a5> Root of config is not an object");
    return Core::ConfigNode(Core::substitude(providers, result.toMap()));
}
