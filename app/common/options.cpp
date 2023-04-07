#include "options.h"

#include <QRegularExpression>

#include <lib/core/exception.h>

QString camelCaseToSnakeCase(const QString& prefix, QString s)
{
    static const auto rx = QRegularExpression("(?<=[a-z0-9])(?=[A-Z])");
    s.replace(rx, "_");
    s.replace(".", "_");
    return (prefix + s).toUpper();
}

QString joinPaths(const QString& p1, const QString& p2)
{
    QString result = p1;
    if (!result.isEmpty())
        result += ".";
    result += p2;
    return result;
}

Options::Options(const QString& envPrefix, const QVariant& config, const QString& path)
    : envPrefix(envPrefix)
    , config(config)
    , path(path)
{
}

Options Options::getGroup(const QString& path) const { return Options(envPrefix, config, joinPaths(this->path, path)); }

QVariant follow(const QVariant& obj, const QString& path)
{
    auto cur = obj;
    for (const auto& s : path.split(".")) {

        switch (cur.type()) {
            case QVariant::Map:
                cur = cur.toMap()[s];
                break;
            case QVariant::List: {
                bool ok;
                auto index = s.toInt(&ok);
                if (!ok)
                    throw Core::InternalErrorException("<06e48fb9>");
                cur = cur.toList()[index];
                break;
            }
            case QVariant::Invalid:
                return QVariant();
            default:
                throw Core::IllegalArgumentException(
                    QString("<83f4a61b> Unsupported node type '%1' on path: %2").arg(cur.type()).arg(path));
        }
    }
    return cur;
}

bool Options::getVariant(const QString& path, QVariant& outValue) const
{
    auto fullPath = joinPaths(this->path, path);

    auto envName = camelCaseToSnakeCase(envPrefix, fullPath).toLocal8Bit();
    auto envVal = std::getenv(envName.data());
    if (envVal) {
        outValue = QString::fromLocal8Bit(envVal);
        return true;
    }

    auto v = follow(config, fullPath);
    if (!v.isNull()) {
        outValue = v;
        return true;
    }

    return false;
}
