#pragma once

#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>

namespace OpenId {

struct Configuration {
    QString issuer;
    QString authorizationEndpoint;
    QString tokenEndpoint;
    QString introspectionEndpoint;
    QString userInfoEndpoint;
    QString jwksUri;
};

struct Key {
    QString kid;
    QString kty;
    QString alg;
};

class Client {
public:
    virtual ~Client();
    virtual QtPromise::QPromise<Configuration> getConfiguration() = 0;
    virtual QtPromise::QPromise<Configuration> getKeys(const Configuration& conf) = 0;
};

}
