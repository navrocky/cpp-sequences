#include "config_node.h"

#include <lib/core/exception.h>
#include <lib/core/qstring_tools.h>

#include "config_provider.h"
#include "lib/config/config_value_provider.h"
#include "path.h"

namespace Config {
namespace {
QList<ConfigNode> infoToList(const ConfigProvider::ListInfo& info, ContextConstPtr ctx, const Path& path)
{
    QList<ConfigNode> result;
    for (int i = 0; i < info.itemsCount; i++) {
        result.push_back(ConfigNode(cpp::assume_not_null(ctx), path + Path({ Path::Index { i } })));
    }
    return result;
}
}

ConfigNode::ConfigNode(const ContextNNConstPtr& ctx, Path&& fullPath)
    : ctx(ctx.as_nullable())
    , fullPath(std::move(fullPath))
{
}

bool ConfigNode::isNull() const
{
    if (!ctx)
        return true;
    for (const auto& p : ctx->configProviders) {
        const auto& nodeType = p->getNodeType(fullPath);
        if (nodeType != ConfigProvider::NodeType::Null)
            return false;
    }
    return true;
}

std::optional<QList<ConfigNode>> ConfigNode::getList() const
{
    if (!ctx)
        return std::nullopt;
    for (const auto& p : ctx->configProviders) {
        const auto& listInfo = p->getListInfo(fullPath);
        if (listInfo)
            return infoToList(*listInfo, ctx, fullPath);
    }
    return std::nullopt;
}

QString ConfigNode::requireValue() const
{
    const auto& v = getValue();
    if (!v)
        throw Core::Exception(
            Core::StdError::ArgumentRequired, QString("<7feaabb9> Option required: %1").arg(fullPath.toString()));
    return *v;
}

ConfigNode::ConfigNode() { }

ConfigNode::ConfigNode(const ConfigNode& other)
    : ctx(other.ctx)
    , fullPath(other.fullPath)
{
}

ConfigNode::ConfigNode(const ContextNNConstPtr& ctx)
    : ctx(ctx.as_nullable())
{
    if (ctx->configProviders.empty())
        throw Core::InternalErrorException("<93e2e992> Config providers list is empty");
}

std::optional<QString> ConfigNode::getValue() const
{
    if (!ctx)
        return std::nullopt;
    for (const auto& p : ctx->configProviders) {
        const auto& v = p->getValue(fullPath);
        if (v)
            return varSubst(*v, ctx->configValueProviders);
    }
    return std::nullopt;
}

ConfigNode ConfigNode::follow(const QString& path) const { return follow(Path::parse(path)); }

ConfigNode ConfigNode::follow(const Path& path) const { return ConfigNode(cpp::assume_not_null(ctx), fullPath + path); }

QList<ConfigNode> ConfigNode::optList() const
{
    const auto& list = getList();
    return list ? *list : QList<ConfigNode> {};
}

QList<ConfigNode> ConfigNode::reqList() const
{
    const auto& list = getList();
    if (!list)
        throw ConfigNodeException(Core::StdError::NotFound, "<17b6f5e0> List expected", fullPath);
    return *list;
}

template <>
std::string strToValue<std::string>(const QString& s)
{
    return s.toStdString();
}

template <>
QString strToValue<QString>(const QString& s)
{
    return s;
}

template <>
bool strToValue<bool>(const QString& s)
{
    return s >> toBool();
}

template <>
int strToValue<int>(const QString& s)
{
    return s >> toInt();
}

template <>
unsigned long strToValue<unsigned long>(const QString& s)
{
    return s >> toInt();
}

template <>
QString getTypeName<int>()
{
    return "int";
}

template <>
QString getTypeName<unsigned long>()
{
    return "uint";
}

template <>
QString getTypeName<bool>()
{
    return "bool";
}

template <>
QString getTypeName<QString>()
{
    return "string";
}

template <>
QString getTypeName<std::string>()
{
    return "string";
}

}
