#include "key_containers_file_store.h"

#include <QDir>
#include <QFile>
#include <QLoggingCategory>
#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#include "name_file.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {
Q_LOGGING_CATEGORY(log, "Crypto::CryptoPor::Impl::KeyContainersFileStore")
}

KeyContainersFileStore::KeyContainersFileStore(const QString& containersPath)
    : containersPath(containersPath)
{
}

KeyContainerFiles KeyContainersFileStore::findContainerFilesByName(const QString& name)
{
    auto dirPath = getContainerDirByName(name);
    if (dirPath.isEmpty())
        return KeyContainerFiles();
    return getFiles(dirPath);
}

void KeyContainersFileStore::saveContainerFiles(const QString& name, const KeyContainerFiles& files)
{
    if (!getContainerDirByName(name).isEmpty())
        throw Core::InternalErrorException(QString("<1b0e65e9> Container already exists: %1").arg(name));
    auto containerPath = containersPath + QDir::separator() + generateUniqueNameForContainer(name);
    if (!QDir().mkpath(containerPath))
        throw Core::InternalErrorException(QString("<fbda44fb> Cannot create directory: %1").arg(containerPath));

    try {
        bool nameFound = false;
        for (const auto& f : files) {

            auto body = f.body;

            // меняем имя на указанное
            if (f.name == "name.key") {
                NameFile nf(body);
                nf.setName(name);
                body = nf.getData();
                nameFound = true;
            }

            auto fileName = containerPath + QDir::separator() + f.name;
            QFile file(fileName);
            if (!file.open(QFile::WriteOnly))
                throw Core::InternalErrorException(QString("<f984a146> Cannot open file for write: %1").arg(fileName));
            if (file.write(body) != body.size())
                throw Core::InternalErrorException(QString("<70a2aff1> Cannot write file: %1").arg(fileName));
        }
        if (!nameFound)
            throw Core::InternalErrorException("<63024216> There is no \"name.key\" in container files");

    } catch (...) {
        // в случае ошибки - удаляем все файлы
        if (!QDir(containerPath).removeRecursively()) {
            qCCritical(log) << "<60605b56> Cannot delete directory:" << containerPath;
        }
        throw;
    }
}

void KeyContainersFileStore::deleteContainerFiles(const QString& name)
{
    auto dir = getContainerDirByName(name);
    if (dir.isEmpty())
        throw Core::InternalErrorException(QString("<8ff519b7> Container files not found by name: %1").arg(name));
    QDir(dir).removeRecursively();
}

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, onlyCharsAndNumbersRx, ("[^a-z0-9]+"))

QString KeyContainersFileStore::generateUniqueNameForContainer(const QString& name)
{
    auto baseName = name.toLower();
    baseName.replace(*onlyCharsAndNumbersRx, "");
    baseName = baseName.left(8);
    int i = 0;
    while (true) {
        auto fileName = QString("%1.%2").arg(baseName).arg(i, 3, 10, QLatin1Char('0'));
        QFileInfo fi(containersPath + QDir::separator() + fileName);
        if (!fi.exists())
            return fileName;
        i++;
    }
}

bool KeyContainersFileStore::isContainerExists(const QString& name)
{
    auto dir = getContainerDirByName(name);
    return !dir.isEmpty();
}

QString KeyContainersFileStore::getContainerDirByName(const QString& name)
{
    QDir d(containersPath);
    auto dirs = d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const auto& fi : qAsConst(dirs)) {
        QFile f(fi.absoluteFilePath() + QDir::separator() + "name.key");
        if (!f.open(QFile::ReadOnly))
            continue;
        auto currentName = NameFile(f.readAll()).getName();
        if (currentName == name)
            return fi.absoluteFilePath();
    }
    return QString();
}

KeyContainerFiles KeyContainersFileStore::getFiles(const QString& dirPath)
{
    KeyContainerFiles result;
    QDir dir(dirPath);
    auto files = dir.entryList(QDir::Files);
    for (const auto& fn : qAsConst(files)) {
        QFile f(dirPath + QDir::separator() + fn);
        if (!f.open(QFile::ReadOnly))
            throw Core::InternalErrorException(QString("<8319f531> Cannot read file: %1").arg(f.fileName()));
        result.push_back({
            .name = fn,
            .body = f.readAll(),
        });
    }
    return result;
}

}
}
}
