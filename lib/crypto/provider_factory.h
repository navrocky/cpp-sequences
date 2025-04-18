#pragma once

#include <map>

#include "provider.h"

namespace Crypto {

/// Фабрика крипто-провайдеров
class ProviderFactory {
public:
    using Factory = std::function<ProviderNNPtr(const ProviderOpts&)>;

    void reg(const QString& name, const Factory& factory) { providers[name] = factory; }

    /// Создание крипто-провайдера по имени
    ProviderNNPtr build(const QString& name, const ProviderOpts& opts) const;

private:
    std::map<QString, Factory> providers;
};

}
