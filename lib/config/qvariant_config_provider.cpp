#include "qvariant_config_provider.h"

#include <lib/core/qvariant_walker.h>

#include "config_node_exception.h"

namespace Config {

namespace {

QVariant mapFindValueByKey(const QVariantMap& m, const QString& key)
{
    // TODO: Придумать как сделать более оптимально, сейчас получается много дополнительной работы происходит
    //       и линейный поиск
    const auto& keys = m.keys();
    for (const auto& k : keys) {
        if (k.compare(key, Qt::CaseInsensitive) == 0)
            return m[k];
    }
    return QVariant();
}

QVariant follow(const QVariant& root, const Path& path)
{
    QVariant v = root;
    for (const auto& it : path.items()) {
        if (v.isNull())
            return QVariant();
        if (std::holds_alternative<Path::Key>(it)) {
            if (v.type() != QVariant::Type::Map)
                throw Core::InternalErrorException("<0334b9f5> Map expected");
            auto m = v.toMap();
            v = mapFindValueByKey(m, std::get<Path::Key>(it).value);
        } else if (std::holds_alternative<Path::Index>(it)) {
            if (v.type() != QVariant::Type::List)
                throw Core::InternalErrorException("<7ec7e129> List expected");
            auto l = v.toList();
            v = l[std::get<Path::Index>(it).value];
        } else {
            throw Core::InternalErrorException("<e3755d63>");
        }
    }
    return v;
}
}

QVariantConfigProvider::QVariantConfigProvider(const QVariant& root)
    : root(root)
{
}

std::optional<QString> QVariantConfigProvider::getValue(const Path& path)
{
    auto v = follow(root, path);
    switch (v.type()) {
        case QVariant::Bool:
            return v.toBool() ? "true" : "false";
        case QVariant::String:
            return v.toString();
        case QVariant::UInt:
        case QVariant::LongLong:
        case QVariant::ULongLong:
        case QVariant::Int:
            return QString::number(v.toInt());
        case QVariant::Double:
            return QString::number(v.toDouble());
        default:
            return std::nullopt;
    }
}

ConfigProvider::NodeType QVariantConfigProvider::getNodeType(const Path& path)
{
    auto v = follow(root, path);
    if (v.isNull())
        return ConfigProvider::NodeType::Null;
    switch (v.type()) {
        case QVariant::Bool:
        case QVariant::String:
        case QVariant::UInt:
        case QVariant::LongLong:
        case QVariant::ULongLong:
        case QVariant::Int:
        case QVariant::Double:
            return ConfigProvider::NodeType::Value;
        case QVariant::Map:
            return ConfigProvider::NodeType::Map;
        case QVariant::List:
            return ConfigProvider::NodeType::List;
        default:
            throw Core::InternalErrorException("<72fcec75>");
    }
}

std::optional<ConfigProvider::ListInfo> QVariantConfigProvider::getListInfo(const Path& path)
{
    const auto& v = follow(root, path);
    if (v.isNull())
        return std::nullopt;
    if (v.type() != QVariant::List)
        throw ConfigNodeException(Core::StdError::IllegalState, "<340a696c> List expected", path);
    return ListInfo {
        .itemsCount = v.toList().size(),
    };
}

}
