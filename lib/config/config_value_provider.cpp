#include "config_value_provider.h"

#include <QRegularExpression>

#include <lib/core/exception.h>

namespace Config {
namespace {
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, substRx, ("\\$\\{([^}]+)\\}"))
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, substContentRx, ("^(([a-z]+):\\/\\/)?([^:]+)(:-(.+))?$"))
}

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

QString varSubst(QString s, const ConfigValueProvidersPtr& providers)
{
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
        return QString();
    return s;
}
}
