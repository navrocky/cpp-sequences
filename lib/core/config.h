#pragma once

#include <QMap>
#include <QString>
#include <QVariant>

namespace Core {

class ConfigNode {
public:
    ConfigNode(const QVariant& n, const QStringList& path = QStringList());

    bool isNull() const;

    const QVariant& getValue() const { return node; }
    const QStringList& getPath() const { return path; }

    ConfigNode follow(const QString& path) const;
    ConfigNode operator[](const QString& path) const { return follow(path); };

    QString optStr() const;
    QString reqStr() const;

    const QList<ConfigNode> optList() const;
    const QList<ConfigNode> reqList() const;

private:
    QVariant node;
    QStringList path;
};

}
