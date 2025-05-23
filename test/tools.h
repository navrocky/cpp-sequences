#pragma once

#include <QByteArray>
#include <QString>

#include <lib/config/config_node.h>
#include <lib/core/types.h>
#include <lib/db/connection.h>

QString getResourceFilePath(const QString& name);
QByteArray readResource(const QString& name);

void writeFile(const QString& name, const QByteArray& data);

class ToStdStringMarker { };

inline ToStdStringMarker toStdString() { return ToStdStringMarker(); }

inline std::string operator>>(const QByteArray& ba, const ToStdStringMarker& marker)
{
    return std::string(ba.data(), ba.size());
}

Config::ConfigNode createEnvConfigNode(const QString& prefix = "SIGNER_");
Config::ConfigNode createConfigNode(const QVariant& v, const Config::Path& path = Config::Path());

#ifdef USE_SQL_STORAGE
DB::ConnectionPtr createTestSqlConnection();
#endif

#ifdef USE_REDIS_STORAGE
DB::ConnectionPtr createTestRedisConnection();
#endif
