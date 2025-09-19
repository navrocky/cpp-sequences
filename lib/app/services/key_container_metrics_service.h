#pragma once

#include <QObject>

#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>

namespace App {
namespace Services {

struct KeyContainerMetricsServiceImpl;

/**
 * Формирует метрики по крипто контейнерам
 */
class KeyContainerMetricsService {
public:
    struct Opts {
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        Crypto::ProviderNNPtr cryptoProvider;
        int checkIntervalInMsecs = 60 * 1000;
    };
    KeyContainerMetricsService(Opts&& opts);

private:
    std::shared_ptr<KeyContainerMetricsServiceImpl> d;
};

}
}
