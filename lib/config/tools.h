#pragma once

#include <map>

#include <QRegularExpression>
#include <QString>

#include "config_provider.h"

namespace Config {
namespace Tools {

using KeyValues = std::map<QString, QString>;

ConfigProvider::NodeType getNodeType(
    const QString& varName, const KeyValues& keyValues, const QRegularExpression& listItemRx);

std::optional<ConfigProvider::ListInfo> getListInfo(
    const QString& varName, const KeyValues& keyValues, const QRegularExpression& listItemRx);
}
}
