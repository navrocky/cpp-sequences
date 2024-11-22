#pragma once

#include <set>

#include <QObject>
#include <QThread>

#include "../../key_containers.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CheckRemovableWorker;

/// Список извлекаемых контейнеров КриптоПРО
class RemovableKeyContainers : public Crypto::RemovableKeyContainers {
    Q_OBJECT
public:
    using NormalizedName = QString;
    using OriginalName = QString;

    struct Opts {
        /// Интервал проверки на изменение списка
        int checkRemovableIntervalMsec;
    };

    RemovableKeyContainers(const RemovableKeyContainers::Opts& opts);
    ~RemovableKeyContainers() override;

    /// Инициировать процесс проверки
    void start();

    /// Получение списка извлекаемых контейнеров, которые в данный момент подключены
    std::vector<RemovableKeyContainer> getList() override;

    /// Получение оригинального имени ключевого контейнера по нормализованному
    /// Для справки: Имена ключевых контейнеров нормализуются (из имени удаляются идентификаторы, зависящие от
    /// порядка подключаения) для правильного сопоставления с сохранёнными именами в БД
    OriginalName findOriginalNameByNormalized(const NormalizedName& name);

private:
    void onChange(std::vector<QString> fqcnsAdded, std::vector<QString> fqcnsRemoved);
    std::shared_ptr<CheckRemovableWorker> checkRemovableWorker;
    std::map<NormalizedName, OriginalName> namesMapping;
};

/// Фоновый поток, отслеживающий изменения в списке контейнеров
class CheckRemovableWorker : public QThread {
    Q_OBJECT
public:
    CheckRemovableWorker(const RemovableKeyContainers::Opts& opts);
    /// Запуск потока
    void run() override;

    /// Остановка потока
    void stop();

    RemovableKeyContainers::Opts opts;

signals:
    void changed(std::vector<QString> fqcnsAdded, std::vector<QString> fqcnsRemoved);

private:
    mutable std::mutex m;
    std::set<QString> lastNames;
    bool stopped;
};

}
}
}
