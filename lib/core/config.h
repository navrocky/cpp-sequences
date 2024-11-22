#pragma once

#include <memory>

#include <QMap>
#include <QString>
#include <QVariant>

#include "exception.h"

namespace Core {

class ConfigNodeException : public Core::Exception {
public:
    ConfigNodeException(const QString& type, const QString& message, const QStringList& path);
};

/// Провайдер значений переменных для подстановки
class ConfigValueProvider {
public:
    virtual ~ConfigValueProvider() { }
    virtual QString name() const = 0;
    virtual QVariant getValue(const QString& varName) const = 0;
};
using ConfigValueProviderPtr = std::shared_ptr<ConfigValueProvider>;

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
using ConfigValueProvidersPtr = std::shared_ptr<ConfigValueProviders>;

/// Осуществляет подстановку в строку значений переменных, состав которых определяется переданным список провайдеров
QVariant substitude(const ConfigValueProvidersPtr& providers, const QVariant& data);

/// Обощённое древовидное хранилище конфигурационных параметров
/// Позволяет обратиться к определённому значению по пути вида "ветка1.ветка2.лист3"
class ConfigNode {
public:
    ConfigNode();
    ConfigNode(const QVariant& n, const QStringList& path = QStringList());

    bool isNull() const;

    const QVariant& getValue() const { return node; }
    const QStringList& getPath() const { return path; }

    ConfigNode follow(const QString& path) const;
    ConfigNode operator[](const QString& path) const { return follow(path); };

    QString optStr() const;
    QString reqStr() const;

    bool optBool(bool defaultValue = false) const;

    int optInt(int defaultValue = 0) const;

    const QList<ConfigNode> optList() const;
    const QList<ConfigNode> reqList() const;

    bool operator==(const ConfigNode& other) const;
    bool operator!=(const ConfigNode& other) const;

private:
    QVariant node;
    QStringList path;
};

}
