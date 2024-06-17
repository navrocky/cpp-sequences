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
        providers[name] = [](const ProviderOpts& opts) { return std::make_shared<const T>(opts); };
    }

    ProviderPtr build(const QString& name, const ProviderOpts& opts) const;

private:
    std::unordered_map<std::string, std::function<ProviderPtr(const ProviderOpts&)>> providers;
};

}
