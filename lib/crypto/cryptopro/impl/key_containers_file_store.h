#pragma once

#include <QString>

#include "../../key_containers.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class KeyContainersFileStore {
public:
    KeyContainersFileStore(const QString& containersPath);

    KeyContainerFiles findContainerFilesByName(const QString& name);
    void saveContainerFiles(const QString& name, const KeyContainerFiles& files);
    void deleteContainerFiles(const QString& name);
    QString generateUniqueNameForContainer(const QString& name);
    bool isContainerExists(const QString& name);

private:
    QString getContainerDirByName(const QString& name);
    KeyContainerFiles getFiles(const QString& dirPath);

    QString containersPath;
};

}
}
}
