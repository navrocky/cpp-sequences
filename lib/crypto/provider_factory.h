#pragma once

#include <unordered_map>

#include "provider.h"

namespace Crypto {

/// Фабрика крипто-провайдеров
class ProviderFactory {
public:
    template <typename T>
    void reg()
    {
        std::string name = T::name().toStdString();
        providers[name] = [](const ProviderOpts& opts) { return makeNNShared<T>(opts); };
    }

    /// Создание крипто-провайдера по имени
    ProviderNNPtr build(const QString& name, const ProviderOpts& opts) const;

private:
    std::unordered_map<std::string, std::function<ProviderNNPtr(const ProviderOpts&)>> providers;
};

}
