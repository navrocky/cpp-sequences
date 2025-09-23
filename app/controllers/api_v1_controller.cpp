// clazy:excludeall=non-pod-global-static

#include "api_v1_controller.h"

#include <QLoggingCategory>
#include <QObject>

#include <lib/app/services/sign_metrics_service.h>
#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
#include <lib/core/exception.h>
#include <lib/core/logger.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>
#include <lib/crypto/tools.h>
#include <lib/key_containers/key_containers.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/provider.h>
#include <lib/two_factor/service.h>
#include <lib/xml/signer.h>

#include "common.h"

using namespace Audit;

namespace {
Q_LOGGING_CATEGORY(log, "ApiV1Controller")

AUDIT_DEFINE_ACTION(V1_RAW_SIGN, "RAW подпись (API v1)")
AUDIT_DEFINE_ACTION(V1_RAW_SIGN_VERIFY, "Проверка RAW подписи (API v1)")
AUDIT_DEFINE_ACTION(V1_SMIME_SIGN, "SMIME подпись (API v1)")
AUDIT_DEFINE_ACTION(V1_CALC_CERT_DIGEST, "Вычисление хэш сертификата (API v1)")
AUDIT_DEFINE_ACTION(V1_XML_DIGITAL_SIGN, "Цифровая подпись XML документа (API v1)")

}

ApiV1Controller::ApiV1Controller(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts)
    : ApiController(requestHandler)
    , opts(std::move(opts))
    , rawSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v1_raw_sign_requests", tr("API V1: Number of raw sign requests")))
    , smimeSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v1_smime_sign_requests", tr("API V1: Number of smime (cms) sign requests")))
    , rawSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v1_raw_sign_verify_requests", tr("API V1: Number of raw sign verify requests")))
    , calcCertDigestRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v1_calc_cert_digest_requests", tr("API V1: Number of calc cert digest requests")))
    , xmlDsigRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v1_xml_dsig_requests", tr("API V1: Number of xml dsig requests")))
{
    HTTP::RequestHandler::RouteOpts routeOpts = { .protectedMethod = true, .heavy = true };

    addRoute(Method::Post, "/raw", routeOpts, this, &ApiV1Controller::rawSign);
    addRoute(Method::Post, "/smime", routeOpts, this, &ApiV1Controller::smimeSign);
    addRoute(Method::Post, "/verify_raw", routeOpts, this, &ApiV1Controller::rawSignVerify);
    addRoute(Method::Post, "/calc_cert_digest", routeOpts, this, &ApiV1Controller::calcCertDigest);
    addRoute(Method::Post, "/xmldsig", routeOpts, this, &ApiV1Controller::xmlDSig);
}

template <typename T>
HttpPromise sign(ApiV1Controller* handler, const ContextPtr& ctx, const ApiV1Controller::Opts& opts, const T& signer,
    const HttpDataPtr& data, const QString& type, Telemetry::Metrics::CounterPtr<uint64_t> counter,
    const Audit::ActionDescriptor& auditAction)
{
    return handler->handleAsync([ctx, handler, data, opts, signer, type, counter, auditAction]() {
        auto certAlias = HTTP::RequiredParameter(data, "cert").asString().trimmed();
        auto content = handler->requireParameter(data, "content").asByteArray();

        counter->inc({
            { "cert", certAlias },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <03747aff> " << type << " sign: cert=" << certAlias
                                             << ", data=" << content.size() << " bytes";
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, certAlias);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), certAlias);

        checkTwoFactor(
            ctx, opts.keyContainersService, opts.twoFactorService, QString("%1 подпись (V1)").arg(type), certAlias);

        Crypto::Data signatureValue;
        try {
            signatureValue = signer->sign(ctx, content, certAlias);
        } catch (const std::exception& e) {
            opts.signMetricsService->recordSignError(ctx, certAlias);
            throw;
        }

        auto certInfo = opts.provider->getCertInfoFetcher()->get(ctx, certAlias);
        auto digest = opts.provider->getDigest()->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, content);
        addDigestAuditAttrs(ctx, digest);

        opts.auditLog->logAction(ctx, auditAction);

        QJsonObject o;
        o["signature"] = QString(signatureValue.toBase64());
        o["certificate"] = QString(certInfo.body.toBase64());
        o["certificate_algorithm"] = certInfo.signatureAlgOid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise ApiV1Controller::rawSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, opts, opts.provider->getSigner(), data, "RAW", rawSignRequests, V1_RAW_SIGN_DESCR);
}

HttpPromise ApiV1Controller::smimeSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, opts, opts.provider->getCMSSigner(), data, "SMIME", smimeSignRequests, V1_SMIME_SIGN_DESCR);
}

HttpPromise ApiV1Controller::rawSignVerify(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);
        auto certAlias = requireParameter(data, "cert").asString().trimmed();
        auto signatureBase64 = requireParameter(data, "signature").asString();
        auto signature = QByteArray::fromBase64(signatureBase64.toUtf8());
        auto content = requireParameter(data, "content").asByteArray();

        rawSignVerifyRequests->inc({
            { "cert", certAlias },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <fd7b180d> Verify RAW signature: cert=" << certAlias
                << ", signature=" << signatureBase64 << ", content=" << content.size() << " bytes";
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, certAlias);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), certAlias);

        auto valid = opts.provider->getSigner()->verify(ctx, content, signature, certAlias);

        auto digest = opts.provider->getDigest()->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, content);
        addDigestAuditAttrs(ctx, digest);

        opts.auditLog->logAction(ctx, V1_RAW_SIGN_VERIFY_DESCR);

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

Crypto::Digest::Algorithm strToDigestAlg(const QString& s)
{
    if (s == "GOST_3411_2012")
        return Crypto::Digest::Algorithm::GOST_3411_2012_256;
    throw Core::IllegalArgumentException(QString("<e73a0595> Unsupported digest algorithm: %1").arg(s));
}

HttpPromise ApiV1Controller::calcCertDigest(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);
        auto certAlias = requireParameter(data, "cert").asString();
        auto algorithm = requireParameter(data, "algorithm").asString();

        calcCertDigestRequests->inc({
            { "cert", certAlias },
            { "algorithm", algorithm },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <7984f18e> Calc cert digest sign: cert=" << certAlias
                << ", algorithm=" << algorithm;
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, certAlias);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), certAlias);

        auto certBody = opts.provider->getCertInfoFetcher()->get(ctx, certAlias).body;
        auto digest = opts.provider->getDigest()->calc(ctx, strToDigestAlg(algorithm), certBody);

        opts.auditLog->logAction(ctx, V1_CALC_CERT_DIGEST_DESCR,
            {
                AUDIT_ATTR(CommonAttrs::DIGEST_ALGORITHM_ATTR, algorithm),
            });

        QJsonObject o;
        o["digest"] = QString(digest.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise ApiV1Controller::xmlDSig(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);
        auto content = requireParameter(data, "content").asByteArray();
        auto references = requireParameter(data, "references").asString();
        auto target = requireParameter(data, "target").asString();
        auto cert = requireParameter(data, "cert").asString();

        calcCertDigestRequests->inc({
            { "cert", cert },
        });

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);

        checkTwoFactor(ctx, opts.keyContainersService, opts.twoFactorService, "Подпись XML документа (V1)", cert);

        QByteArray signedContent;
        try {
            signedContent
                = opts.xmlSigner->sign(ctx, content, references, target, cert, XML::Signer::Algorithm::XMLDSigSmev);
        } catch (const std::exception&) {
            opts.signMetricsService->recordSignError(ctx, cert);
            throw;
        }

        opts.auditLog->logAction(ctx, V1_XML_DIGITAL_SIGN_DESCR,
            {
                AUDIT_ATTR(CommonAttrs::REFERENCES_ATTR, references),
                AUDIT_ATTR(CommonAttrs::TARGET_ATTR, target),
            });

        QJsonObject o;
        o["signed_content"] = QString::fromUtf8(signedContent);
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}
