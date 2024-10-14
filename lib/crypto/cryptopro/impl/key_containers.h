#pragma once

#include <lib/core/required_ptr.h>
#include <mutex>

#include <QThread>

#include "../../key_containers.h"
#include "definitions.h"

class QThread;

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CheckRemovableWorker : public QThread {
    Q_OBJECT
public:
    struct Opts {
        KeyContainersEnumeratorNNPtr keyContainersEnumerator;
        int checkRemovableIntervalMsec;
    };

    CheckRemovableWorker(Opts&& opts);
    void run() override;

    // получить имена контейнеров
    std::vector<QString> getFqcns() const;

    void stop();

signals:
    void changed(std::vector<QString> fqcnsAdded, std::vector<QString> fqcnsRemoved);

private:
    mutable std::mutex m;
    Opts opts;
    std::set<QString> fqcns;
    bool stopped;
};

class KeyContainers : public Crypto::KeyContainers {
public:
    struct Opts {
        RequiredPtr<Mutex> mutex;
        RequiredPtr<KeyContainersFileStore> store;
        RequiredPtr<CryptoContextProvider> cryptoContextProvider;
        // время проверки на появление и исчезновение извлекаемых носителей. 0 - не включать проверку
        int checkRemovableIntervalMsec = 0;
        KeyContainersEnumeratorNNPtr keyContainersEnumerator;
    };

    KeyContainers(const Opts& opts);
    ~KeyContainers();

    void validate(const ContextPtr& ctx, KeyContainer& keyContainer) const override;
    void validatePin(const ContextPtr& ctx, const QString& name, const QString& pin) const override;
    void remove(const ContextPtr& ctx, const KeyContainer& keyContainer) const override;

    std::vector<QString> getRemovableFQCNs() override;

    void start();

private:
    void checkAndFixFileNames(KeyContainerFiles& files) const;
    void validateContainer(const ContextPtr& ctx, const KeyContainer& kc) const;

    Opts opts;
    std::shared_ptr<CheckRemovableWorker> checkRemovableWorker;
};
}
}
}
