#pragma once

#include <optional>
#include <variant>
#include <vector>

#include <QSharedData>
#include <QString>

namespace Config {

/// Путь в конфигурации. Примеры:
///  - простой "key"
///  - проход по вложенным объектам "key.subkey.subkeyinner"
///  - проход по элементу списка "list.0.subkey"
class Path {
public:
    struct Key {
        QString value;
    };
    struct Index {
        int value;
    };

    using Items = std::vector<std::variant<Key, Index>>;

    Path();
    Path(const Path& other);
    Path(Path&& p);
    Path(Items&& items);

    static Path parse(const QString& s);

    const Items& items() const { return d->items; }

    Path operator+(const Path& other) const;
    void operator=(const Path& other);

    QString toString() const;

private:
    struct Body : public QSharedData {
        Items items;
    };

    QSharedDataPointer<Body> d;
};

}
