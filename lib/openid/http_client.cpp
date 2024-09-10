#include "http_client.h"

namespace OpenId {

HttpClient::HttpClient(const QString& configurationUrl)
    : configurationUrl(configurationUrl)
{
}

QtPromise::QPromise<Configuration> HttpClient::getConfiguration() { }

QtPromise::QPromise<Configuration> HttpClient::getKeys(const Configuration& conf) { }

}
