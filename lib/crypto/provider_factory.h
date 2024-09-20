#pragma once

#include <unordered_map>

#include "provider.h"

namespace Crypto {

class ProviderFactory {
public:
    template <typename T>
    void reg()
    {
        std::string name = T::name().toStdString();
        providers[name] = [](const ProviderOpts& opts) { return makeShared<T>(opts); };
    }

    ProviderNNPtr build(const QString& name, const ProviderOpts& opts) const;

private:
    std::unordered_map<std::string, std::function<ProviderNNPtr(const ProviderOpts&)>> providers;
};

}
