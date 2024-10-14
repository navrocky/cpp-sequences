#include "api_v1_controller.h"

#include <QLoggingCategory>

#include <lib/audit/log.h>
#include <lib/core/exception.h>
#include <lib/core/logger.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/provider.h>
#include <lib/xml/signer.h>

namespace {
Q_LOGGING_CATEGORY(log, "ApiV1Controller")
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
    const QString& auditActionName)
{
    return handler->handleAsync([ctx, handler, data, opts, signer, type, counter, auditActionName]() {
        auto certAlias = HTTP::RequiredParameter(data, "cert").asString().trimmed();
        auto content = handler->requireParameter(data, "content").asByteArray();

        counter->inc({
            { "cert", certAlias },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <03747aff> " << type << " sign: cert=" << certAlias
                                             << ", data=" << content.size() << " bytes";
        }

        auto signatureValue = signer->sign(ctx, content, certAlias);

        auto certInfo = opts.provider->getCertInfoFetcher()->get(ctx, certAlias);

        opts.auditLog->logAction(ctx, auditActionName,
            {
                LOG_VAR(certAlias),
            });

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
    return sign(this, ctx, opts, opts.provider->getSigner(), data, "RAW", rawSignRequests, "raw");
}

HttpPromise ApiV1Controller::smimeSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, opts, opts.provider->getCMSSigner(), data, "SMIME", smimeSignRequests, "smime");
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

        auto valid = opts.provider->getSigner()->verify(ctx, content, signature, certAlias);

        opts.auditLog->logAction(ctx, "verify_raw",
            {
                LOG_VAR(certAlias),
            });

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

        auto certBody = opts.provider->getCertInfoFetcher()->get(ctx, certAlias).body;
        auto digest = opts.provider->getDigest()->calc(ctx, strToDigestAlg(algorithm), certBody);

        opts.auditLog->logAction(ctx, "calc_cert_digest",
            {
                LOG_VAR(certAlias),
                LOG_VAR(algorithm),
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

        auto signedContent
            = opts.xmlSigner->sign(ctx, content, references, target, cert, XML::Signer::Algorithm::XMLDSigSmev);

        opts.auditLog->logAction(ctx, "xmldsig",
            {
                LOG_VAR(cert),
                LOG_VAR(references),
                LOG_VAR(target),
            });

        QJsonObject o;
        o["signed_content"] = QString::fromUtf8(signedContent);
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}
