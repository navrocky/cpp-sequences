#pragma once

#include <lib/3rdparty/yaml-cpp/include/yaml-cpp/yaml.h>

#include <QVariant>

namespace Core {

QVariant convertYamlNodeToQVariant(const YAML::Node& node);
YAML::Node convertQVariantToYamlNode(const QVariant& node);

}
