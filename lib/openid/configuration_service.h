#pragma once

#include <lib/core/async_lazy.h>
#include <lib/core/promise.h>

#include "configuration.h"
#include "definitions.h"

namespace OpenId {

class ConfigurationService {
public:
    ~ConfigurationService();

    virtual Promise<ConfigurationPtr> getConfiguration() = 0;
    virtual Promise<Keys> getKeys() = 0;
};

class ConfigurationServiceImpl : public ConfigurationService {
public:
    struct Opts {
        QString configurationUrl;
        ClientPtr client;
    };

    ConfigurationServiceImpl(const Opts& opts);

    Promise<ConfigurationPtr> getConfiguration() override;
    Promise<Keys> getKeys() override;

private:
    Opts opts;
    AsyncLazy<ConfigurationPtr> conf;
    AsyncLazy<Keys> keys;
};

}
