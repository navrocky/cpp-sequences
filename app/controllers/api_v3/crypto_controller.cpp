#include "crypto_controller.h"

#include <functional>

#include <QJsonObject>
#include <QLoggingCategory>
#include <QStringList>
#include <QtConcurrent>

#include <lib/app/services/sign_metrics_service.h>
#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
#include <lib/core/base64_tools.h>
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

#include "../common.h"

using namespace Audit;

namespace ApiV3 {

namespace {
Q_LOGGING_CATEGORY(log, "ApiV3Controller")

AUDIT_DEFINE_ACTION(V3_CALC_DIGEST, "Вычисление хэш (v3)")
AUDIT_DEFINE_ACTION(V3_RAW_SIGN, "RAW подпись (v3)")
AUDIT_DEFINE_ACTION(V3_RAW_SIGN_VERIFY, "Проверка RAW подписи (v3)")
AUDIT_DEFINE_ACTION(V3_RAW_SIGN_HASH, "RAW подпись хэш (v3)")
AUDIT_DEFINE_ACTION(V3_RAW_SIGN_HASH_VERIFY, "Проверка RAW подписи хэш (v3)")
AUDIT_DEFINE_ACTION(V3_CMS_SIGN, "CMS подпись (v3)")
AUDIT_DEFINE_ACTION(V3_CMS_SIGN_VERIFY, "Проверка CMS подписи (v3)")
AUDIT_DEFINE_ACTION(V3_XML_SIGN, "Подпись XML документа (v3)")
AUDIT_DEFINE_ACTION(V3_XML_SIGN_VERIFY, "Проверка подписи XML документа (v3)")

XML::Signer::Algorithm algorithmFromStr(const QString& s)
{
    auto lowered = s.toLower();
    if (lowered == "xml_dsig")
        return XML::Signer::Algorithm::XMLDSig;
    if (lowered == "xml_dsig_smev")
        return XML::Signer::Algorithm::XMLDSigSmev;
    throw Core::IllegalArgumentException(QString("<07a1305c> XML signing mode is not supported: $1").arg(s));
}

Q_GLOBAL_STATIC_WITH_ARGS(QStringList, xmlContentTypes, ({ "application/xml", "text/xml" }))

QString validateContentType(HttpDataPtr data, const QStringList& validContentTypes)
{
    QString contentType = validContentTypes.first();
    if (data->request->header("Content-Type", &contentType)) {
        if (!validContentTypes.contains(contentType))
            throw Core::IllegalArgumentException("<e55e093a> Invalid content type");
    }
    return contentType;
}

}

CryptoController::CryptoController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts)
    : HTTP::ApiController(requestHandler, { .basePath = "/v3" })
    , opts(std::move(opts))
    , calcDigestRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_calc_digest_requests", tr("API V3: Number of calc digest requests")))
    , rawSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_raw_sign_requests", tr("API V3: Number of raw sign requests")))
    , rawSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_raw_sign_verify_requests", tr("API V3: Number of raw sign verify requests")))
    , rawSignHashRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_raw_sign_hash_requests", tr("API V3: Number of raw sign hash requests")))
    , rawSignHashVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_raw_sign_hash_verify_requests", tr("API V3: Number of raw sign hash verify requests")))
    , cmsSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_cms_sign_requests", tr("API V3: Number of CMS sign requests")))
    , cmsSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_cms_sign_verify_requests", tr("API V3: Number of CMS sign verify requests")))
    , xmlSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_xml_sign_requests", tr("API V3: Number of XML sign requests")))
    , xmlSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_xml_sign_verify_requests", tr("API V3: Number of XML sign verify requests")))
    , getCertRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_cert_info_requests", tr("API V3: Number of get certificate requests")))
{
    HTTP::RequestHandler::RouteOpts routeOpts = { .protectedMethod = true, .heavy = true };

    addRoute(Method::Post, "/digest/calc", routeOpts, this, &CryptoController::calcDigest);
    addRoute(Method::Post, "/raw_sign/sign", routeOpts, this, &CryptoController::rawSign);
    addRoute(Method::Post, "/raw_sign/verify", routeOpts, this, &CryptoController::rawSignVerify);
    addRoute(Method::Post, "/raw_sign_hash/sign", routeOpts, this, &CryptoController::rawSignHash);
    addRoute(Method::Post, "/raw_sign_hash/verify", routeOpts, this, &CryptoController::rawSignHashVerify);
    addRoute(Method::Post, "/cms_sign/sign", routeOpts, this, &CryptoController::cmsSign);
    addRoute(Method::Post, "/cms_sign/verify", routeOpts, this, &CryptoController::cmsSignVerify);
    addRoute(Method::Post, "/xml_sign/sign", routeOpts, this, &CryptoController::xmlSign);
    addRoute(Method::Post, "/xml_sign/verify", routeOpts, this, &CryptoController::xmlSignVerify);
    addRoute(Method::Get, "/cert/info", routeOpts, this, &CryptoController::getCertInfo);
}

HttpPromise CryptoController::calcDigest(HttpDataPtr data)
{
    auto digest = opts.provider->getDigest();
    return handleAsync([this, data, digest]() {
        auto ctx = getCtx(data);
        auto algorithm = requireParameter(data, "algorithm").asString();
        auto dataToProcess = data->request->body();

        calcDigestRequests->inc({
            { "algorithm", algorithm },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <605e86d4> Calc digest: algorithm=" << algorithm
                                             << ", data=" << dataToProcess.size() << " bytes";
        }

        auto digestValue = digest->calc(ctx, Crypto::Digest::stringToAlgorithm(algorithm), dataToProcess);
        auto digestValueBase64 = QString(digestValue.toBase64());

        addDigestAuditAttrs(ctx, digestValue);

        opts.auditLog->logAction(ctx, V3_CALC_DIGEST_DESCR,
            {
                AUDIT_ATTR(CommonAttrs::DIGEST_ALGORITHM_ATTR, algorithm),
            });

        QJsonObject o;
        o["digest"] = digestValueBase64;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise sign(CryptoController* handler, const ContextPtr& ctx, const CryptoController::Opts& opts, const T& signer,
    const HttpDataPtr& data, const QString& type, Telemetry::Metrics::CounterPtr<uint64_t> counter,
    const Audit::ActionDescriptor& auditAction)
{
    return handler->handleAsync([handler, ctx, data, signer, type, counter, opts, auditAction]() {
        auto cert = handler->requireParameter(data, "cert").asString();
        auto dataToProcess = data->request->body();

        counter->inc({
            { "cert", cert },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <177ce1e9> " << type << " sign: cert=" << cert
                                             << ", data=" << dataToProcess.size() << " bytes";
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);

        if (!ctx->skipAuditLog) {
            auto digest
                = opts.provider->getDigest()->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, dataToProcess);
            addDigestAuditAttrs(ctx, digest);
        }

        checkTwoFactor(
            ctx, opts.keyContainersService, opts.twoFactorService, QString("%1 подпись (V3)").arg(type), cert);

        QByteArray signatureValue;
        try {
            signatureValue = signer->sign(ctx, dataToProcess, cert);
        } catch (const std::exception&) {
            opts.signMetricsService->recordSignError(ctx, cert);
            throw;
        }

        opts.auditLog->logAction(ctx, auditAction);

        QJsonObject o;
        o["signature"] = QString(signatureValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise verify(CryptoController* handler, const ContextPtr& ctx, const CryptoController::Opts& opts,
    const T& signer, const HttpDataPtr& data, const QString& type, Telemetry::Metrics::CounterPtr<uint64_t> counter,
    const Audit::ActionDescriptor& auditAction)
{
    return handler->handleAsync([handler, ctx, data, signer, type, counter, opts, auditAction]() {
        auto cert = handler->requireParameter(data, "cert").asString();
        auto signature = handler->requireParameter(data, "signature").asString().toUtf8() >> Core::Base64::decode();

        counter->inc({
            { "cert", cert },
        });

        auto dataToProcess = data->request->body();

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <903f1fee> Verify " << type
                                             << " sign: cert=" << cert << ", signature=" << signature.size() << " bytes"
                                             << ", data=" << dataToProcess.size() << " bytes";
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);

        auto valid = signer->verify(ctx, dataToProcess, signature, cert);

        if (!ctx->skipAuditLog) {
            auto digest
                = opts.provider->getDigest()->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, dataToProcess);
            addDigestAuditAttrs(ctx, digest);
            opts.auditLog->logAction(ctx, auditAction);
        }

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise CryptoController::rawSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, opts, opts.provider->getSigner(), data, "RAW", rawSignRequests, V3_RAW_SIGN_DESCR);
}

HttpPromise ApiV3::CryptoController::rawSignHash(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);
        auto cert = requireParameter(data, "cert").asString();
        auto hashBase64 = requireParameter(data, "hash").asString();

        rawSignHashRequests->inc({
            { "cert", cert },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <4ca7ccce> Raw sign hash: cert=" << cert << ", hash=" << hashBase64;
        }

        auto hash = hashBase64.toUtf8() >> Core::Base64::decode();

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);

        checkTwoFactor(ctx, opts.keyContainersService, opts.twoFactorService, "RAW подпись хэш документа (V3)", cert);

        QByteArray signatureValue;
        try {
            signatureValue = opts.provider->getSigner()->signHash(ctx, hash, cert);
        } catch (const std::exception&) {
            opts.signMetricsService->recordSignError(ctx, cert);
            throw;
        }

        addDigestAuditAttrs(ctx, hash);
        opts.auditLog->logAction(ctx, V3_RAW_SIGN_HASH_DESCR);

        QJsonObject o;
        o["signature"] = QString(signatureValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise CryptoController::rawSignVerify(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return verify(
        this, ctx, opts, opts.provider->getSigner(), data, "RAW", rawSignVerifyRequests, V3_RAW_SIGN_VERIFY_DESCR);
}

HttpPromise ApiV3::CryptoController::rawSignHashVerify(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);
        auto cert = requireParameter(data, "cert").asString();
        auto hashBase64 = requireParameter(data, "hash").asString();
        auto signature = requireParameter(data, "signature").asString().toUtf8() >> Core::Base64::decode();

        rawSignHashVerifyRequests->inc({
            { "cert", cert },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <00e51f1e> Verify raw sign hash: cert=" << cert
                                             << ", signature=" << signature.size() << " bytes"
                                             << ", hash=" << hashBase64;
        }

        auto hash = hashBase64.toUtf8() >> Core::Base64::decode();
        auto valid = opts.provider->getSigner()->verifyHash(ctx, hash, signature, cert);

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);
        addDigestAuditAttrs(ctx, hash);
        opts.auditLog->logAction(ctx, V3_RAW_SIGN_HASH_VERIFY_DESCR);

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise CryptoController::cmsSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, opts, opts.provider->getCMSSigner(), data, "CMS", cmsSignRequests, V3_CMS_SIGN_DESCR);
}

HttpPromise CryptoController::cmsSignVerify(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return verify(
        this, ctx, opts, opts.provider->getCMSSigner(), data, "CMS", cmsSignVerifyRequests, V3_CMS_SIGN_VERIFY_DESCR);
}

QString dateToStr(const QDateTime& dt) { return dt.toString(Qt::ISODate); }

HttpPromise CryptoController::getCertInfo(HttpDataPtr data)
{
    auto fetcher = opts.provider->getCertInfoFetcher();
    return handleAsync([this, data, fetcher] {
        auto ctx = getCtx(data);
        auto cert = requireParameter(data, "cert").asString();

        getCertRequests->inc({
            { "cert", cert },
        });

        auto info = fetcher->get(ctx, cert);

        QJsonObject o;
        o["body"] = QString::fromUtf8(info.body.toBase64());
        o["serial"] = QString::fromUtf8(info.serial.toHex());
        o["issuer"] = info.issuer;
        o["subject"] = info.subject;
        o["notBefore"] = dateToStr(info.notBefore);
        o["notAfter"] = dateToStr(info.notAfter);
        o["signatureAlgOid"] = info.signatureAlgOid;

        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));

        return data;
    });
}

HttpPromise CryptoController::xmlSign(HttpDataPtr data)
{
    return handleAsync([this, data] {
        auto ctx = getCtx(data);
        validateContentType(data, *xmlContentTypes);

        auto references = requireParameter(data, "references").asString();
        auto target = requireParameter(data, "target").asString();
        auto cert = requireParameter(data, "cert").asString();
        auto algorithm = requireParameter(data, "algorithm").asString();
        auto dataToProcess = data->request->body();

        auto alg = algorithmFromStr(algorithm);

        xmlSignRequests->inc({
            { "cert", cert },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <af01077b> XML sign: cert=" << cert << ", references=" << references
                << ", target=" << target << ", algorithm=" << algorithm << ", data=" << dataToProcess.size()
                << " bytes";
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);

        checkTwoFactor(ctx, opts.keyContainersService, opts.twoFactorService, "Подпись XML документа (V3)", cert);

        QByteArray signedContent;
        try {
            signedContent = opts.xmlSigner->sign(ctx, dataToProcess, references, target, cert, alg);
        } catch (const std::exception&) {
            opts.signMetricsService->recordSignError(ctx, cert);
            throw;
        }

        opts.auditLog->logAction(ctx, V3_XML_SIGN_DESCR,
            {
                AUDIT_ATTR(CommonAttrs::REFERENCES_ATTR, references),
                AUDIT_ATTR(CommonAttrs::TARGET_ATTR, target),
                AUDIT_ATTR(CommonAttrs::SIGN_ALGORITHM_ATTR, algorithm),
            });

        QJsonObject o;
        o["signed_content"] = QString(signedContent);
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise CryptoController::xmlSignVerify(HttpDataPtr data)
{
    return handleAsync([this, data] {
        auto ctx = getCtx(data);
        validateContentType(data, *xmlContentTypes);

        auto xml = data->request->body();

        xmlSignVerifyRequests->inc();

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <280d5ca3> XML sign verify: xml=" << xml.size() << " bytes";
        }

        auto valid = opts.xmlSigner->verify(ctx, xml);

        opts.auditLog->logAction(ctx, V3_XML_SIGN_VERIFY_DESCR, {});

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

}
