#pragma once

#include <lib/core/async_lazy.h>
#include <lib/core/definitions.h>
#include <lib/core/promise.h>

#include "configuration.h"
#include "definitions.h"

namespace OpenId {

class ConfigurationService {
public:
    virtual ~ConfigurationService();

    virtual Promise<ConfigurationNNPtr> getConfiguration(const ContextPtr& ctx) = 0;
    virtual Promise<Keys> getKeys(const ContextPtr& ctx) = 0;
    virtual void resetCache() = 0;
};

class ConfigurationServiceImpl : public ConfigurationService {
public:
    struct Opts {
        QString configurationUrl;
        ClientNNPtr client;
    };

    ConfigurationServiceImpl(const Opts& opts);

    Promise<ConfigurationNNPtr> getConfiguration(const ContextPtr& ctx) override;
    Promise<Keys> getKeys(const ContextPtr& ctx) override;

    void resetCache() override;

private:
    Opts opts;
    AsyncLazy<ConfigurationNNPtr> conf;
    AsyncLazy<Keys> keys;
};

}
