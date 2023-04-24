#pragma once

#include <unordered_map>

#include <lib/core/config.h>

#include "definitions.h"

namespace Crypto {

class ProviderFactory {
public:
    template <typename T>
    void reg()
    {
        std::string name = T::name().toStdString();
        providers[name] = [](const Core::ConfigNode& config) { return std::make_shared<const T>(config); };
    }

    ProviderPtr build(const QString& name, const Core::ConfigNode& config) const;

private:
    std::unordered_map<std::string, std::function<ProviderPtr(const Core::ConfigNode&)>> providers;
};

}
