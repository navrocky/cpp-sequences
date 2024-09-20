#include "configuration_service.h"

#include "client.h"

namespace OpenId {

ConfigurationService::~ConfigurationService() { }

ConfigurationServiceImpl::ConfigurationServiceImpl(const Opts& opts)
    : opts(opts)
{
}

Promise<ConfigurationNNPtr> ConfigurationServiceImpl::getConfiguration()
{
    auto optsCopy = opts;
    return conf.get([optsCopy]() { return optsCopy.client->getConfiguration(optsCopy.configurationUrl); });
}

Promise<Keys> ConfigurationServiceImpl::getKeys()
{
    auto optsCopy = opts;
    auto keysCopy = keys;
    return getConfiguration().then([optsCopy, keysCopy](const ConfigurationNNPtr& conf) {
        auto p = keysCopy.get([optsCopy, conf]() { return optsCopy.client->getKeys(conf->jwksUri); });
        return p;
    });
}

}
