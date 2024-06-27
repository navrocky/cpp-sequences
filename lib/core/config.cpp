#include "config.h"

#include <QRegularExpression>

#include "exception.h"
#include "optional.hpp"

namespace Core {

namespace {
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, substRx, ("\\$\\{([^}]+)\\}"))
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, substContentRx, ("^(([a-z]+):\\/\\/)?([^:]+)(:-(.+))?$"))

void parseSubst(const QString& in, QString& type, QString& name, QString& defaultValue)
{
    auto m = substContentRx->match(in);
    if (!m.hasMatch())
        throw Core::IllegalArgumentException(QString("<80c42c94> Invalid substitution format: %1").arg(in));
    type = m.captured(2);
    name = m.captured(3);
    if (name.isEmpty())
        throw Core::IllegalArgumentException(
            QString("<756e26c2> Name cannot be empty for substitution: %1").arg(m.captured(0)));
    defaultValue = m.captured(5);
}

QVariant varSubst(const QVariant& v, const ConfigValueProvidersPtr& providers)
{
    if (v.type() != QVariant::String)
        return v;
    auto s = v.toString();
    bool allNulls = true;
    bool hasMatches = false;
    while (true) {
        auto m = substRx->match(s);
        if (!m.hasMatch())
            break;
        hasMatches = true;
        QString type, name, defaultValue;
        parseSubst(m.captured(1), type, name, defaultValue);
        auto v = providers->getValue(type, name);
        if (v.isNull())
            v = defaultValue;
        else
            allNulls = false;
        s.replace(m.capturedStart(0), m.capturedLength(0), v.toString());
    }
    if (allNulls && hasMatches && s.isEmpty())
        return QVariant();
    return s;
}

QMap<QString, QVariant> mapKeysToLower(const QMap<QString, QVariant>& m)
{
    QMap<QString, QVariant> result;
    for (const auto& k : m.keys()) {
        result[k.toLower()] = m[k];
    }
    return result;
}
}

ConfigNodeException::ConfigNodeException(const QString& type, const QString& message, const QStringList& path)
    : Core::Exception(type, QString("%1, path=%2").arg(message, path.join(".")))
{
}

ConfigNode::ConfigNode() { }

ConfigNode::ConfigNode(const QVariant& n, const QStringList& path)
    : node(n)
    , path(path)
{
}

bool ConfigNode::isNull() const { return node.isNull(); }

ConfigNode ConfigNode::follow(const QString& path) const
{
    QVariant curNode = node;
    auto curPath = this->path;
    const auto& splittedPath = path.toLower().split(".");
    for (const auto& n : splittedPath) {
        curPath << n;
        switch (curNode.type()) {
            case QVariant::Map:
                curNode = mapKeysToLower(curNode.toMap())[n];
                break;
            case QVariant::List: {
                bool ok;
                curNode = curNode.toList()[n.toInt(&ok)];
                if (!ok)
                    throw IllegalArgumentException(
                        QString("<8a4424db> Cannot follow into list because path step is not an index: path=%1")
                            .arg(curPath.join(".")));
                break;
            }
            case QVariant::Invalid:
                if (!curNode.isNull())
                    throw IllegalArgumentException(
                        QString("<64443791> Cannot follow into invalid node by path: %1").arg(curPath.join(".")));
                break;
            default:
                throw IllegalArgumentException(QString("<6c589f28> Cannot follow into \"%1\" by path: %2")
                                                   .arg(curNode.typeName(), curPath.join(".")));
        }
    }
    return ConfigNode(curNode, curPath);
}

template <typename T>
nonstd::optional<T> convertVariant(const QVariant& v, const QStringList& path)
{
    return nonstd::nullopt;
}

template <>
nonstd::optional<QString> convertVariant(const QVariant& v, const QStringList& path)
{
    switch (v.type()) {
        case QVariant::String:
            return v.toString();
        default:
            throw ConfigNodeException(StdError::IllegalArgument, "<04126252> String value expected", path);
    }
}

template <>
nonstd::optional<QList<QVariant>> convertVariant(const QVariant& v, const QStringList& path)
{
    if (!v.canConvert<QList<QVariant>>())
        throw ConfigNodeException(StdError::IllegalArgument, "<fb7033ef> List value expected", path);
    return v.value<QList<QVariant>>();
}

template <>
nonstd::optional<int> convertVariant(const QVariant& v, const QStringList& path)
{
    switch (v.type()) {
        case QVariant::String: {
            bool ok;
            auto res = v.toString().toInt(&ok);
            if (!ok)
                throw ConfigNodeException(StdError::IllegalArgument, "<b9498cc7> Invalid integer format", path);
            return res;
        }
        case QVariant::Int:
            return v.toInt();
        default:
            throw ConfigNodeException(StdError::IllegalArgument, "<04126252> Integer value expected", path);
    }
    return nonstd::nullopt;
}

template <>
nonstd::optional<bool> convertVariant(const QVariant& v, const QStringList& path)
{
    switch (v.type()) {
        case QVariant::String: {
            auto s = v.toString().toLower().trimmed();
            if (s == "true" || s == "on" || s == "1")
                return true;
            else if (s == "false" || s == "off" || s == "0")
                return false;
            else
                throw ConfigNodeException(
                    StdError::IllegalArgument, QString("<a865714a> Invalid boolean value: %1").arg(s), path);
        }
        case QVariant::Bool:
            return v.toBool();
        default:
            throw ConfigNodeException(StdError::IllegalArgument, "<35fc653f> Boolean value expected", path);
    }
}

template <typename T>
nonstd::optional<T> optVal(const QVariant& v, const QString& typeName, const QStringList& path)
{
    if (v.isNull())
        return nonstd::nullopt;

    auto res = convertVariant<T>(v, path);
    if (!res.has_value())
        throw ConfigNodeException(
            StdError::IllegalArgument, QString("<a2d214af> Expected %1 value").arg(typeName), path);

    return res;
}

template <typename T>
T reqVal(const QVariant& v, const QString& typeName, const QStringList& path)
{
    auto val = optVal<T>(v, typeName, path);
    if (val.has_value())
        return val.value();
    else
        throw ArgumentRequiredException(
            QString("<75265a35> Require %1 value by path: %2").arg(typeName, path.join(".")));
}

QString ConfigNode::optStr() const { return optVal<QString>(node, "string", path).value_or(QString()); }

QString ConfigNode::reqStr() const { return reqVal<QString>(node, "string", path); }

bool ConfigNode::optBool(bool defaultValue) const { return optVal<bool>(node, "boolean", path).value_or(defaultValue); }

int ConfigNode::optInt(int defaultValue) const { return optVal<int>(node, "integer", path).value_or(defaultValue); }

QList<ConfigNode> varListToNodes(const QList<QVariant>& list, const QStringList& path)
{
    QList<ConfigNode> result;
    for (int i = 0; i < list.size(); i++) {
        auto newPath = path;
        newPath << QString::number(i);
        result.append(ConfigNode(list[i], newPath));
    }
    return result;
}

const QList<ConfigNode> ConfigNode::optList() const
{
    const auto& optList = optVal<QList<QVariant>>(node, "list", path);
    if (!optList.has_value())
        return QList<ConfigNode>();
    return varListToNodes(optList.value(), path);
}

const QList<ConfigNode> ConfigNode::reqList() const
{
    return varListToNodes(reqVal<QList<QVariant>>(node, "list", path), path);
}

bool ConfigNode::operator==(const ConfigNode& other) const { return node == other.node && path == other.path; }

bool ConfigNode::operator!=(const ConfigNode& other) const { return !(*this == other); }

void ConfigValueProviders::add(const ConfigValueProviderPtr& provider)
{
    providers.push_back(provider);
    if (!defaultProvider)
        defaultProvider = provider;
}

QVariant ConfigValueProviders::getValue(const QString& type, const QString& name) const
{
    if (type.isEmpty())
        return defaultProvider->getValue(name);
    auto it = std::find_if(providers.cbegin(), providers.cend(), [&type](const auto& p) { return p->name() == type; });
    if (it == providers.cend())
        throw Core::NotFoundException(QString("<5d782832> Not found config value provider by type: %1").arg(type));
    return (*it)->getValue(name);
}

QVariant substitude(const ConfigValueProvidersPtr& providers, const QVariant& data)
{
    switch (data.type()) {
        case QVariant::String: {
            return varSubst(data, providers);
            break;
        }
        case QVariant::StringList: {
            QStringList res;
            auto sl = data.toStringList();
            for (auto it = sl.cbegin(); it != sl.cend(); ++it) {
                res << varSubst(*it, providers).toString();
            }
            return res;
        }
        case QVariant::List: {
            QList<QVariant> res;
            auto l = data.toList();
            for (auto it = l.cbegin(); it != l.cend(); ++it) {
                res << substitude(providers, *it);
            }
            return res;
        }
        case QVariant::Map: {
            QMap<QString, QVariant> res;
            auto m = data.toMap();
            for (auto it = m.cbegin(); it != m.cend(); ++it) {
                res[it.key()] = substitude(providers, it.value());
            }
            return res;
        }
        default:
            return data;
    }
}

}
