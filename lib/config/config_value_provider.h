#pragma once

#include <QString>
#include <QVariant>

#include "definitions.h"

namespace Config {

/// Провайдер значений переменных для подстановки
class ConfigValueProvider {
public:
    virtual ~ConfigValueProvider() { }
    virtual QString name() const = 0;
    virtual QVariant getValue(const QString& varName) const = 0;
};

/// Список провайдеров значений переменных для подстановки
class ConfigValueProviders {
public:
    void add(const ConfigValueProviderPtr& provider);

    template <typename T>
    void add()
    {
        add(std::make_shared<T>());
    }

    QVariant getValue(const QString& type, const QString& name) const;

private:
    std::vector<ConfigValueProviderPtr> providers;
    ConfigValueProviderPtr defaultProvider;
};

/// Подстановка значений в строку, используя провайдеры
QString varSubst(QString s, const ConfigValueProvidersPtr& providers);

}
