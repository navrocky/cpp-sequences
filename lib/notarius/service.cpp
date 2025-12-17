// clazy:excludeall=non-pod-global-static
#include "service.h"

#include <QLoggingCategory>

#include <lib/audit/common_attrs.h>
#include <lib/core/exception.h>
#include <lib/core/logger.h>
#include <lib/core/yaml_tools.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>
#include <lib/crypto/tools.h>
#include <lib/key_containers/key_containers.h>
#include <lib/two_factor/service.h>

#include <proto/api.pb.h>

#include <config.h>

using namespace Audit;

namespace {
Q_LOGGING_CATEGORY(log, "Notarius::Service")

AUDIT_DEFINE_ACTION(SIGN, "Подпись (Notarius)")
AUDIT_DEFINE_ACTION(VERIFY, "Проверка подписи (Notarius)")

QVariant hideSecretsInConfig(const QVariant& node);

QVariantList processList(const QVariantList& list)
{
    QVariantList res;
    for (const auto& v : list) {
        res.push_back(hideSecretsInConfig(v));
    }
    return res;
}

QVariantMap processMap(const QVariantMap& map)
{
    QVariantMap res;
    for (const auto& key : map.keys()) {
        const auto& v = map.value(key);
        if (key.contains("password", Qt::CaseInsensitive) || key.contains("secret", Qt::CaseInsensitive)
            || key.contains("pin", Qt::CaseInsensitive))
            res[key] = "***";
        else
            res[key] = hideSecretsInConfig(v);
    }
    return res;
}

QVariant hideSecretsInConfig(const QVariant& node)
{
    if (node.type() == QVariant::Map) {
        return processMap(node.toMap());
    } else if (node.type() == QVariant::List) {
        return processList(node.toList());
    } else {
        return node;
    }
}

}

namespace Notarius {

namespace {
const char* GOST3411_2012_256withGOST3410_2012_256 = "GOST3411_2012_256withGOST3410_2012_256";
const char* GOST3411_2012_512withGOST3410_2012_512 = "GOST3411_2012_512withGOST3410_2012_512";
const char* ID_TC26_SIGNWITHDIGEST_GOST3410_12_256 = "1.2.643.7.1.1.3.2";
const char* ID_TC26_SIGNWITHDIGEST_GOST3410_12_512 = "1.2.643.7.1.1.3.3";

std::string signAlgOidToAlg(const std::string& algOid)
{
    if (algOid == ID_TC26_SIGNWITHDIGEST_GOST3410_12_256)
        return GOST3411_2012_256withGOST3410_2012_256;
    if (algOid == ID_TC26_SIGNWITHDIGEST_GOST3410_12_512)
        return GOST3411_2012_512withGOST3410_2012_512;
    throw Core::IllegalArgumentException(
        QString("<23b7181d> Unsupported alg OID: %1").arg(QString::fromStdString(algOid)));
}

}

Service::Service(Opts&& opts)
    : opts(std::move(opts))
{
    auto processedConfig = hideSecretsInConfig(this->opts.configuration);
    auto yaml = Core::convertQVariantToYamlNode(processedConfig);
    configuration = QString::fromStdString(YAML::Dump(yaml));

    auto infoHashAlgorithm = Crypto::Digest::algorithmToString(opts.infoHashAlgorithm);

    Core::logInit(log, "<d5758735>",
        {
            LOG_VAR(this->opts.infoExpiresInSec),
            LOG_VAR(this->opts.healthCheckExpiresInSec),
            LOG_VAR(this->opts.instanceId),
            LOG_VAR(this->opts.gitCommit),
            LOG_VAR(this->opts.name),
            LOG_VAR(this->opts.group),
            LOG_VAR(this->opts.version),
            LOG_VAR(infoHashAlgorithm),
        });
}

QByteArray Service::getCertificate(const ContextPtr& ctx, const QByteArray& request)
{
    CertificateRequest req;
    if (!req.ParseFromArray(request.data(), request.size()))
        throw Core::IllegalArgumentException("<2d965fee> Cannot parse certificate request Protobuf message");
    auto certId = QString::fromStdString(req.certificateid());
    auto info = opts.cryptoProvider->getCertInfoFetcher()->get(ctx, certId);

    CertificateResponse response;
    response.mutable_data()->set_certificate(info.body.toStdString());
    response.mutable_data()->set_serial(info.serial.toHex().toStdString());

    QByteArray res(response.ByteSizeLong(), 0);
    if (!response.SerializeToArray(res.data(), res.size()))
        throw Core::IllegalArgumentException("<925dea39> Cannot serialize certificate response Protobuf message");
    return res;
}

QByteArray Service::sign(const ContextPtr& ctx, const QByteArray& request)
{
    SignRequest req;
    if (!req.ParseFromArray(request.data(), request.size()))
        throw Core::IllegalArgumentException("<a1d61a53> Cannot parse sign request Protobuf message");

    auto certId = QString::fromStdString(req.certificateid());
    auto reqSignAlgorithm = QString::fromStdString(req.algorithm());
    auto data = QByteArray::fromStdString(req.data());

    if (log().isDebugEnabled()) {
        qCDebug(log).noquote().nospace() << ctx << " <60d6ca6b> Sign: cert=" << certId << ", data=" << data.size()
                                         << " bytes";
    }

    // addKeyInfoAuditAttrs(ctx, opts.keyContainersService, certId);
    Crypto::addCertInfoAuditAttrs(ctx, opts.cryptoProvider->getCertInfoFetcher(), certId);

    if (opts.twoFactorService) {
        auto kc = opts.keyContainersService->findByNameOrAliasOrId(ctx, certId);
        if (kc)
            opts.twoFactorService->verificationRequestAndThrow(
                ctx, kc->twoFactorMode, { .operation = "Notarius: Подпись данных" });
    }

    auto info = opts.cryptoProvider->getCertInfoFetcher()->get(ctx, certId);
    auto signAlgorithm = QString::fromStdString(signAlgOidToAlg(info.signatureAlgOid.toStdString()));

    if (!reqSignAlgorithm.isEmpty() && reqSignAlgorithm != signAlgorithm)
        throw Core::IllegalArgumentException(
            QString("<25b48ac4> Requested invalid sign algorithm: %1, expected algoritm: %2")
                .arg(reqSignAlgorithm, signAlgorithm));

    auto signature = opts.cryptoProvider->getSigner()->sign(ctx, data, certId);

    opts.auditLog->logAction(ctx, SIGN_DESCR,
        {
            AUDIT_ATTR(CommonAttrs::SIGN_ALGORITHM_ATTR, signAlgorithm),
        });

    SignResponse response;
    response.mutable_data()->set_algorithm(signAlgorithm.toStdString());
    response.mutable_data()->set_certificate(info.body.toStdString());
    response.mutable_data()->set_signature(signature.toStdString());

    QByteArray res(response.ByteSizeLong(), 0);
    if (!response.SerializeToArray(res.data(), res.size()))
        throw Core::InternalErrorException("<338415fb> Cannot serialize sign response Protobuf message");
    return res;
}

QByteArray Service::verify(const ContextPtr& ctx, const QByteArray& request)
{
    VerifyRequest req;
    if (!req.ParseFromArray(request.data(), request.size()))
        throw Core::IllegalArgumentException("<c89896eb> Cannot parse verify request Protobuf message");

    auto cert = QByteArray::fromStdString(req.certificate());
    auto signature = QByteArray::fromStdString(req.signature());
    auto data = QByteArray::fromStdString(req.data());

    auto info = opts.cryptoProvider->getCertInfoFetcher()->getByData(ctx, cert);

    auto isValid = opts.cryptoProvider->getSigner()->verify(ctx, data, signature, cert);

    opts.auditLog->logAction(ctx, VERIFY_DESCR,
        {
            AUDIT_ATTR(CommonAttrs::CERT_SUBJECT_ATTR, info.subject),
        });

    VerifyResponse response;
    response.mutable_res()->set_isvalid(isValid);

    QByteArray res(response.ByteSizeLong(), 0);
    if (!response.SerializeToArray(res.data(), res.size()))
        throw Core::InternalErrorException("<14187383> Cannot serialize verify response Protobuf message");
    return res;
}

ComponentInfoResponse Service::getComponentInfo(const ContextPtr& ctx)
{
    auto now = QDateTime::currentDateTime();
    ComponentInfoResponse res;
    fillBaseInfoResponse(ctx, res, now, opts.infoExpiresInSec);
    auto& info = res.info;
    info.configuration = configuration;
    info.createdAt = now;
    info.gitCommit = opts.gitCommit;
    info.group = opts.group;
    info.name = opts.name;
    info.version = opts.version;
    return res;
}

HealthCheckResponse Service::healthCheck(const ContextPtr& ctx)
{
    HealthCheckResponse res;
    fillBaseInfoResponse(ctx, res, QDateTime::currentDateTime(), opts.healthCheckExpiresInSec);
    return res;
}

void Service::fillBaseInfoResponse(const ContextPtr& ctx, BaseInfoResponse& res, const QDateTime& now, int expiresInSec)
{
    auto digest = opts.cryptoProvider->getDigest()->calc(ctx, opts.infoHashAlgorithm, configuration.toUtf8());
    res.hash = digest.toBase64(QByteArray::Base64UrlEncoding);
    res.instanceId = opts.instanceId;
    res.expireAt = now.addSecs(expiresInSec);
}

}
