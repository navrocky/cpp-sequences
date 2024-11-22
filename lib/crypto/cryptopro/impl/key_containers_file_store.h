#pragma once

#include <QString>

#include "../../key_containers.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Хранилище файлов ключевых контейнеров в системных папках КриптоПРО CSP
class KeyContainersFileStore {
public:
    KeyContainersFileStore(const QString& containersPath);

    /// Поиск ключевого контейнера по имени
    KeyContainerFiles findContainerFilesByName(const QString& name);

    /// Сохранение файлов ключевого контейнера по имени
    void saveContainerFiles(const QString& name, const KeyContainerFiles& files);

    /// Удаление файлов ключевого контейнера по имени
    void deleteContainerFiles(const QString& name);

    /// Генерация уникального имени папки с файлами контейнера по имени
    QString generateUniqueNameForContainer(const QString& name);

    /// Проверка на наличие сохранённого контейнера по имени
    bool isContainerExists(const QString& name);

private:
    QString getContainerDirByName(const QString& name);
    KeyContainerFiles getFiles(const QString& dirPath);

    QString containersPath;
};

}
}
}
