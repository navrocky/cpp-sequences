#include "config_node_exception.h"

namespace Config {

ConfigNodeException::ConfigNodeException(const QString& type, const QString& message, const Path& path)
    : Core::Exception(type, QString("%1. path=%2").arg(message, path.toString()))
{
}

}
