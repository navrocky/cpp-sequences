#pragma once

#include <lib/core/async_lazy.h>
#include <lib/core/promise.h>

#include "configuration.h"
#include "definitions.h"

namespace OpenId {

class ConfigurationService {
public:
    virtual ~ConfigurationService();

    virtual Promise<ConfigurationNNPtr> getConfiguration() = 0;
    virtual Promise<Keys> getKeys() = 0;
};

class ConfigurationServiceImpl : public ConfigurationService {
public:
    struct Opts {
        QString configurationUrl;
        ClientNNPtr client;
    };

    ConfigurationServiceImpl(const Opts& opts);

    Promise<ConfigurationNNPtr> getConfiguration() override;
    Promise<Keys> getKeys() override;

private:
    Opts opts;
    AsyncLazy<ConfigurationNNPtr> conf;
    AsyncLazy<Keys> keys;
};

}
