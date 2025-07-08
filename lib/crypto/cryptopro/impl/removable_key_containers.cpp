#include "removable_key_containers.h"

#include <QLoggingCategory>
#include <QRegularExpression>

#include "key_containers_enumerator.h"

#include <lib/core/std_tools.h>

using namespace std;

Q_DECLARE_METATYPE(std::vector<QString>)

Q_LOGGING_CATEGORY(log, "Crypto::CryptoPro::Impl::RemovableKeyContainers")

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, NORMALIZE_REMOVABLE_KC_NAME_RX,
    ("\\s+[0-9a-f]{2}\\s[0-9a-f]{2}\\s*", QRegularExpression::CaseInsensitiveOption))

/// Функция нормализации имени ключевого контейнера
QString normalizeRemovableKCName(const QString& name)
{
    QString res = name;
    res.remove(*NORMALIZE_REMOVABLE_KC_NAME_RX);
    return res;
}
}

RemovableKeyContainers::RemovableKeyContainers(const Opts& opts)
    : checkRemovableWorker(make_shared<CheckRemovableWorker>(opts))
{
    connect(checkRemovableWorker.get(), &CheckRemovableWorker::changed, this, &RemovableKeyContainers::onChange);
}

RemovableKeyContainers::~RemovableKeyContainers()
{
    // остановка потока
    checkRemovableWorker->stop();
    checkRemovableWorker->wait();
}

void RemovableKeyContainers::start()
{
    // запуск потока, если указан интервал проверки
    if (checkRemovableWorker->opts.checkRemovableIntervalMsec > 0)
        checkRemovableWorker->start();
}

std::vector<RemovableKeyContainer> RemovableKeyContainers::getList()
{
    return namesMapping >> mapToVector([](const auto& p) { return RemovableKeyContainer { .name = p.first }; });
}

RemovableKeyContainers::OriginalName RemovableKeyContainers::findOriginalNameByNormalized(const NormalizedName& name)
{
    auto it = namesMapping.find(name);
    return it != namesMapping.end() ? it->second : QString();
}

void RemovableKeyContainers::onChange(std::vector<QString> fqcnsAdded, std::vector<QString> fqcnsRemoved)
{
    vector<RemovableKeyContainer> added;
    vector<RemovableKeyContainer> removed;
    for (const auto& c : fqcnsAdded) {
        auto n = normalizeRemovableKCName(c);
        namesMapping[n] = c;
        added.push_back({ .name = n });
    }
    for (const auto& c : fqcnsRemoved) {
        auto n = normalizeRemovableKCName(c);
        namesMapping.erase(n);
        removed.push_back({ .name = n });
    }
    emit listChanged(added, removed);
}

CheckRemovableWorker::CheckRemovableWorker(const RemovableKeyContainers::Opts& opts)
    : opts(opts)
    , stopped(false)
{
}

void CheckRemovableWorker::run()
{
    // основной цикл потока
    while (!stopped) {
        // получаем текущий список имен ключевых контейнеров
        auto names = KeyContainersEnumerator::enumNames({ KeyContainersEnumerator::KeyType::Hardware }) >> toSet();

        std::set<QString> lastNamesSet;
        {
            unique_lock l(m);
            lastNamesSet = lastNames;
            lastNames = names;
        }

        // определяем какие ключи появились
        std::vector<QString> added;
        for (const auto& n : names) {
            if (lastNamesSet.find(n) == lastNamesSet.end())
                added.push_back(n);
        }
        // определяем какие ключи пропали
        std::vector<QString> removed;
        for (const auto& n : lastNamesSet) {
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

void CheckRemovableWorker::stop() { stopped = true; }

}
}
}
