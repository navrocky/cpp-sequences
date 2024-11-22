#pragma once

#include <optional>
#include <vector>

#include <QObject>
#include <QString>

#include <lib/core/definitions.h>

namespace Crypto {

/// Ключевой контейнер с файлами. Формат и набор файлов зависит от провайдера
struct KeyContainer {
    struct File {
        QString name;
        QByteArray body;
    };

    /// Идентификатор контейнера
    QString id;
    /// Признак извлекаемости контейнера
    bool removable;
    /// Имя контейнера
    QString name;
    /// Группа к которой относится контейнер
    QString group;
    /// PIN для открытия контейнера
    QString pin;
    /// Файлы контейнера
    std::vector<File> files;
};

using KeyContainerFiles = std::vector<KeyContainer::File>;

/// Поставщик ключевых контейнеров по запросу крипто провайдера
/// Крипто провайдер в случае, если у него не нашлось запрашиваемого крипто контейнера обращается к этому поставщику
/// для получения контейнера и последующего его импорта.
class KeyContainerProvider {
public:
    virtual ~KeyContainerProvider() { }

    /// Возвращает информацию о ключевом контейнере по запросу
    /// @param nameOrAliasOrId имя, алиас или идентификатор ключевого контейнера
    virtual std::optional<KeyContainer> provide(const ContextPtr& ctx, const QString& nameOrAliasOrId) const = 0;
};

/// Провайдеро специфичные операции производимые с хранимыми ключевыми контейнерами
class KeyContainers {
public:
    virtual ~KeyContainers() { }

    /// Валидация файлов ключевого контейнера. Проверяется формат, возможность загрузить.
    /// Не проверяются даты начала и окончания действия. Формат файлов может быть разный в зависимости от провайдера
    /// Валидация может сконвертировать файлы в удобный для хранения формат, скорректировать имя на основании файлов
    /// контейнера
    virtual void validate(const ContextPtr& ctx, KeyContainer& keyContainer) const = 0;

    /// Проверить ПИН для ключевого контейнера
    virtual void validatePin(const ContextPtr& ctx, const QString& name, const QString& pin) const = 0;

    /// Удаление контейнера из внутреннего хранилища. Некоторые криптопровайдеры держат контейнеры у себя в своих
    /// локальных хранилищах, если пользователь удаляет контейнер через API надо подчистить его ещё во внутреннем
    /// хранилище.
    virtual void remove(const ContextPtr& ctx, const KeyContainer& keyContainer) const = 0;
};

// Описатель извлекаемого ключевого контейнера
struct RemovableKeyContainer {
    QString name;
};

/// Список извлекаемых контейнеров
class RemovableKeyContainers : public QObject {
    Q_OBJECT
public:
    /// Получение списка извлекаемых контейнеров, которые в данный момент подключены
    virtual std::vector<RemovableKeyContainer> getList() = 0;

signals:
    /// Сигнал передающий информацию, какие контейнеры появились, какие исчезли
    void listChanged(std::vector<RemovableKeyContainer> added, std::vector<RemovableKeyContainer> removed);
};

}
