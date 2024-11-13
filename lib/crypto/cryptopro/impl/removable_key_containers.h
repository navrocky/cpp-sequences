#pragma once

#include <set>

#include <QObject>
#include <QThread>

#include "../../key_containers.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CheckRemovableWorker;

class RemovableKeyContainers : public Crypto::RemovableKeyContainers {
    Q_OBJECT
public:
    using NormalizedName = QString;
    using OriginalName = QString;

    struct Opts {
        KeyContainersEnumeratorNNPtr keyContainersEnumerator;
        int checkRemovableIntervalMsec;
    };

    RemovableKeyContainers(const RemovableKeyContainers::Opts& opts);
    ~RemovableKeyContainers() override;

    void start();

    std::vector<RemovableKeyContainer> getList() override;

    OriginalName findOriginalNameByNormalized(const NormalizedName& name);

private:
    void onChange(std::vector<QString> fqcnsAdded, std::vector<QString> fqcnsRemoved);
    std::shared_ptr<CheckRemovableWorker> checkRemovableWorker;
    std::map<NormalizedName, OriginalName> namesMapping;
};

class CheckRemovableWorker : public QThread {
    Q_OBJECT
public:
    CheckRemovableWorker(const RemovableKeyContainers::Opts& opts);
    void run() override;

    void stop();

    RemovableKeyContainers::Opts opts;

signals:
    void changed(std::vector<QString> fqcnsAdded, std::vector<QString> fqcnsRemoved);

private:
    mutable std::mutex m;
    std::set<QString> fqcns;
    bool stopped;
};

}
}
}
