#include "key_containers.h"

#include <map>
#include <set>

#include <QFileInfo>
#include <QLoggingCategory>
#include <QThread>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>
#include <lib/core/id_generator.h>
#include <lib/core/std_tools.h>

#include "key_containers_enumerator.h"
#include "key_containers_file_store.h"
#include "name_file.h"
#include "signer.h"
#include "tools.h"

using namespace std;

Q_DECLARE_METATYPE(std::vector<QString>)

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

Q_LOGGING_CATEGORY(log, "Crypto::CryptoPro::Impl::KeyContainers")

Q_GLOBAL_STATIC_WITH_ARGS(std::set<QString>, VALID_FILE_NAMES,
    ({
        "header.key",
        "masks.key",
        "masks2.key",
        "name.key",
        "primary.key",
        "primary2.key",
    }));

}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// ValidationKeyContainerProvider

class ValidationKeyContainerProvider : public KeyContainerProvider {
public:
    ValidationKeyContainerProvider(const KeyContainer& kc)
        : kc(kc)
    {
    }
    std::optional<KeyContainer> provide(const ContextPtr& ctx, const QString& nameOrAliasOrId) const override
    {
        return kc;
    }

private:
    KeyContainer kc;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// KeyContainers

KeyContainers::KeyContainers(const Opts& opts)
    : opts(opts)
    , checkRemovableWorker(make_shared<CheckRemovableWorker>(CheckRemovableWorker::Opts {
          .keyContainersEnumerator = opts.keyContainersEnumerator,
          .checkRemovableIntervalMsec = opts.checkRemovableIntervalMsec,
      }))
{
    connect(
        checkRemovableWorker.get(), &CheckRemovableWorker::changed, this, &KeyContainers::removableContainersChanged);
}

KeyContainers::~KeyContainers()
{
    checkRemovableWorker->stop();
    checkRemovableWorker->wait();
}

void KeyContainers::checkAndFixFileNames(KeyContainerFiles& files) const
{
    // проверяем имена файлов и убираем название папки из имени файла

    // считаем количество файлов
    std::map<QString, int> counts;
    for (auto& f : files) {
        QFileInfo fi(f.name);
        // сохраняем имя файла без папки
        f.name = fi.fileName();
        // если имя файла невалидно - кидаем ошибку
        if (VALID_FILE_NAMES->find(f.name) == VALID_FILE_NAMES->end())
            throw Core::IllegalArgumentException(QString("<f7dfbc06> Unsupported file: %1").arg(f.name));
        counts[f.name]++;
    }

    // если файл повторяется больше одного раза - ошибка
    for (const auto& fn : *VALID_FILE_NAMES) {
        int cnt = counts[fn];
        if (cnt == 0)
            throw Core::IllegalArgumentException(QString("<a4426879> File \"%1\" expected but not found").arg(fn));
        if (cnt > 1)
            throw Core::IllegalArgumentException(QString("<c1b60653> File \"%1\" is present several times").arg(fn));
    }
}

void KeyContainers::validateContainer(const ContextPtr& ctx, const KeyContainer& kc) const
{
    // пытаемся разместить контейнер со случайным именем и открыть контекст
    auto containerName = Core::UuidIdGenerator().generate();
    finalize
    {
        try {
            opts.store->deleteContainerFiles(containerName);
        } catch (const Core::Exception& e) {
            qCCritical(log) << e.what();
        }
    };

    KeyContainer kcCopy = kc;
    kcCopy.group = QString();
    kcCopy.name = containerName;

    auto keyContainerProvider = std::make_shared<ValidationKeyContainerProvider>(kcCopy);

    ConfigPtr config;

    auto cryptoContextProvider = std::make_shared<Crypto::CryptoPro::Impl::CryptoContextProvider>(
        Crypto::CryptoPro::Impl::CryptoContextProvider::Opts {
            .config = config,
            .keyContainerProvider = keyContainerProvider,
            .store = opts.store,
        });

    Signer signer(Signer::Opts {
        .config = config,
        .m = opts.mutex,
        .cryptoContextProvider = cryptoContextProvider,
    });
    signer.sign(ctx, QByteArray(), containerName, { .reverseSignature = true });
}

void KeyContainers::validate(const ContextPtr& ctx, KeyContainer& keyContainer) const
{
    checkAndFixFileNames(keyContainer.files);
    validateContainer(ctx, keyContainer);

    // Ищем name.key в файлах
    auto nameFileIt = std::find_if(
        keyContainer.files.begin(), keyContainer.files.end(), [](const auto& f) { return f.name == "name.key"; });
    if (nameFileIt == keyContainer.files.end())
        throw Core::InternalErrorException("<7ed3f126> Name file not found");
    auto& nameFile = *nameFileIt;
    NameFile nf(nameFile.body);

    // прописываем в файл полное имя контейнера с группой
    // если указано было имя, то берем его, иначе берем ID в качестве имени
    auto name = keyContainer.name.isEmpty() ? keyContainer.id : keyContainer.name;
    nf.setName(getContainerFullName(keyContainer.group, name));
    nameFile.body = nf.getData();
}

void KeyContainers::validatePin(const ContextPtr& ctx, const QString& name, const QString& pin) const
{
    // TODO: провалидировать PIN
}

void KeyContainers::remove(const ContextPtr& ctx, const KeyContainer& keyContainer) const
{
    auto fullName = getContainerFullName(keyContainer.group, keyContainer.name);
    opts.store->deleteContainerFiles(fullName);
}

void KeyContainers::start()
{
    if (opts.checkRemovableIntervalMsec > 0)
        checkRemovableWorker->start();
}

std::vector<QString> KeyContainers::getRemovableFQCNs() { return checkRemovableWorker->getFqcns(); }

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// CheckRemovableWorker

CheckRemovableWorker::CheckRemovableWorker(Opts&& opts)
    : opts(std::move(opts))
    , stopped(false)
{
}

void CheckRemovableWorker::run()
{
    while (!stopped) {
        auto names = opts.keyContainersEnumerator->enumContainerNames({ .enumHardwareKeys = true }) >> toSet();

        std::set<QString> oldNames;
        {
            unique_lock<mutex> l(m);
            oldNames = fqcns;
            fqcns = names;
        }

        // определяем какие ключи появились
        std::vector<QString> added;
        for (const auto& n : names) {
            if (oldNames.find(n) == oldNames.end())
                added.push_back(n);
        }
        // определяем какие ключи пропали
        std::vector<QString> removed;
        for (const auto& n : oldNames) {
            if (names.find(n) == names.end())
                removed.push_back(n);
        }

        if (!added.empty() || !removed.empty()) {
            qCDebug(log) << "<33f8580c> Key containers added: [" << (added >> joinToString(", ")) << "], removed: ["
                         << (removed >> joinToString(", ")) << "]";
            emit changed(added, removed);
        }

        QThread::msleep(opts.checkRemovableIntervalMsec);
    }
}

std::vector<QString> CheckRemovableWorker::getFqcns() const
{
    unique_lock<mutex> l(m);
    return fqcns >> toVector();
}

void CheckRemovableWorker::stop() { stopped = true; }

}
}
}
