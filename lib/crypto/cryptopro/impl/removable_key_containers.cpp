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
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, NORMALIZE_REMOVABLE_KC_NAME_RX, ("\\s+[0-9]{2}\\s[0-9]{2}\\s*"))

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
    checkRemovableWorker->stop();
    checkRemovableWorker->wait();
}

void RemovableKeyContainers::start()
{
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

void CheckRemovableWorker::stop() { stopped = true; }

}
}
}
