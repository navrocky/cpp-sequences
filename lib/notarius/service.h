#pragma once

#include <QDateTime>

#include <config.h>
#include <lib/app/services/definitions.h>
#include <lib/audit/definitions.h>
#include <lib/core/context.h>
#include <lib/crypto/definitions.h>
#include <lib/crypto/digest.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>
#include <lib/two_factor/definitions.h>

namespace Notarius {

struct InfoResponse {
    QString configuration;
    QDateTime createdAt;
    QString gitCommit;
    QString group;
    QString name;
    QString version;
};

struct BaseInfoResponse {
    QDateTime expireAt;
    QString hash;
    QString instanceId;
};

struct ComponentInfoResponse : public BaseInfoResponse {
    InfoResponse info;
};

struct HealthCheckResponse : public BaseInfoResponse { };

class Service {
public:
    struct Opts {
        Crypto::ProviderNNPtr cryptoProvider;
        Audit::LogNNPtr auditLog;
        TwoFactor::ServicePtr twoFactorService;
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        App::Services::SignMetricsServiceNNPtr signMetricsService;
        int infoExpiresInSec = 5 * 60;
        int healthCheckExpiresInSec = 1 * 60;
        QString instanceId;
        QVariant configuration;
        QString gitCommit = GIT_REVISION;
        QString name = "notarius-ng-server";
        QString group = "ru.rtlabs.nsud";
        QString version = APP_VERSION;
        Crypto::Digest::Algorithm infoHashAlgorithm = Crypto::Digest::Algorithm::GOST_3411_2012_256;
    };

    Service(Opts&& opts);

    QByteArray getCertificate(const ContextPtr& ctx, const QByteArray& request);
    QByteArray sign(const ContextPtr& ctx, const QByteArray& request);
    QByteArray verify(const ContextPtr& ctx, const QByteArray& request);
    ComponentInfoResponse getComponentInfo(const ContextPtr& ctx);
    HealthCheckResponse healthCheck(const ContextPtr& ctx);

private:
    void fillBaseInfoResponse(const ContextPtr& ctx, BaseInfoResponse& res, const QDateTime& now, int expiresInSec);

    Opts opts;
    QString configuration;
};

}
