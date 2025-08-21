#include "configuration_service.h"

#include <lib/core/class_logger.h>
#include <lib/core/logger.h>

#include "client.h"

CLASS_LOGGER(ConfigurationServiceImpl)

namespace OpenId {

ConfigurationService::~ConfigurationService() { }

ConfigurationServiceImpl::ConfigurationServiceImpl(const Opts& opts)
    : opts(opts)
{
    Core::logInit(log, "<89a842a1>",
        {
            LOG_VAR(opts.configurationUrl),
        });
}

Promise<ConfigurationNNPtr> ConfigurationServiceImpl::getConfiguration(const ContextPtr& ctx)
{
    auto optsCopy = opts;
    return conf.get([optsCopy, ctx]() { return optsCopy.client->getConfiguration(ctx, optsCopy.configurationUrl); });
}

Promise<Keys> ConfigurationServiceImpl::getKeys(const ContextPtr& ctx)
{
    auto optsCopy = opts;
    auto keysCopy = keys;
    return getConfiguration(ctx).then([optsCopy, keysCopy, ctx](const ConfigurationNNPtr& conf) {
        auto p = keysCopy.get([optsCopy, conf, ctx]() { return optsCopy.client->getKeys(ctx, conf->jwksUri); });
        return p;
    });
}

void ConfigurationServiceImpl::resetCache()
{
    conf.reset();
    keys.reset();
}
}
