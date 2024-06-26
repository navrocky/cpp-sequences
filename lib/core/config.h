#pragma once

#include <memory>

#include <QMap>
#include <QString>
#include <QVariant>

namespace Core {

class ConfigValueProvider {
public:
    virtual ~ConfigValueProvider() { }
    virtual QString name() const = 0;
    virtual QVariant getValue(const QString& varName) const = 0;
};
using ConfigValueProviderPtr = std::shared_ptr<ConfigValueProvider>;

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

QVariant substitude(const ConfigValueProvidersPtr& providers, const QVariant& data);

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

    const QList<ConfigNode> optList() const;
    const QList<ConfigNode> reqList() const;

    bool operator==(const ConfigNode& other) const;
    bool operator!=(const ConfigNode& other) const;

private:
    QVariant node;
    QStringList path;
};

}
