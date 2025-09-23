// clazy:excludeall=non-pod-global-static
#include "api_v2_controller.h"

#include <functional>

#include <QJsonObject>
#include <QLoggingCategory>
#include <QStringList>
#include <QtConcurrent>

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
Q_LOGGING_CATEGORY(log, "ApiV2Controller")

AUDIT_DEFINE_ACTION(V2_CALC_DIGEST, "Вычисление хэш (API v2)")
AUDIT_DEFINE_ACTION(V2_RAW_SIGN, "RAW подпись (API v2)")
AUDIT_DEFINE_ACTION(V2_RAW_SIGN_VERIFY, "Проверка RAW подписи (API v2)")
AUDIT_DEFINE_ACTION(V2_CMS_SIGN, "CMS подпись (API v2)")
AUDIT_DEFINE_ACTION(V2_CMS_SIGN_VERIFY, "Проверка CMS подписи (API v2)")
AUDIT_DEFINE_ACTION(V2_XML_SIGN, "Подпись XML документа (API v2)")
AUDIT_DEFINE_ACTION(V2_XML_SIGN_VERIFY, "Проверка подписи XML документа (API v2)")

XML::Signer::Algorithm algorithmFromStr(const QString& s)
{
    auto lowered = s.toLower();
    if (lowered == "xml_dsig")
        return XML::Signer::Algorithm::XMLDSig;
    if (lowered == "xml_dsig_smev")
        return XML::Signer::Algorithm::XMLDSigSmev;
    throw Core::IllegalArgumentException(QString("<33bc21a5> XML signing mode is not supported: %1").arg(s));
}

Q_GLOBAL_STATIC_WITH_ARGS(QStringList, xmlContentTypes, ({ "application/xml", "text/xml" }))

QString validateContentType(HttpDataPtr data, const QStringList& validContentTypes)
{
    QString contentType = validContentTypes.first();
    if (data->request->header("Content-Type", &contentType)) {
        if (!validContentTypes.contains(contentType))
            throw Core::IllegalArgumentException("<3dffd5cb> Invalid content type");
    }
    return contentType;
}

}

ApiV2Controller::ApiV2Controller(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts)
    : ApiController(requestHandler, { .basePath = "/v2" })
    , opts(std::move(opts))
    , calcDigestRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_calc_digest_requests", tr("API V2: Number of calc digest requests")))
    , rawSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_raw_sign_requests", tr("API V2: Number of raw sign requests")))
    , rawSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_raw_sign_verify_requests", tr("API V2: Number of raw sign verify requests")))
    , cmsSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_cms_sign_requests", tr("API V2: Number of CMS sign requests")))
    , cmsSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_cms_sign_verify_requests", tr("API V2: Number of CMS sign verify requests")))
    , xmlSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_xml_sign_requests", tr("API V2: Number of XML sign requests")))
    , xmlSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_xml_sign_verify_requests", tr("API V2: Number of XML sign verify requests")))
    , getCertRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_cert_info_requests", tr("API V2: Number of get certificate requests")))
{
    HTTP::RequestHandler::RouteOpts routeOpts = { .protectedMethod = true, .heavy = true };

    addRoute(Method::Post, "/calc_digest", routeOpts, this, &ApiV2Controller::calcDigest);
    addRoute(Method::Post, "/raw_sign", routeOpts, this, &ApiV2Controller::rawSign);
    addRoute(Method::Post, "/raw_sign_verify", routeOpts, this, &ApiV2Controller::rawSignVerify);
    addRoute(Method::Post, "/cms_sign", routeOpts, this, &ApiV2Controller::cmsSign);
    addRoute(Method::Post, "/cms_sign_verify", routeOpts, this, &ApiV2Controller::cmsSignVerify);
    addRoute(Method::Post, "/xml_sign", routeOpts, this, &ApiV2Controller::xmlSign);
    addRoute(Method::Post, "/xml_sign_verify", routeOpts, this, &ApiV2Controller::xmlSignVerify);
    addRoute(Method::Get, "/get_cert_info", routeOpts, this, &ApiV2Controller::getCertInfo);
}

HttpPromise ApiV2Controller::calcDigest(HttpDataPtr data)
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
            qCDebug(log).noquote().nospace() << data->requestId << " <be87ef63> Calc digest: algorithm=" << algorithm
                                             << ", data=" << dataToProcess.size() << " bytes";
        }

        auto digestValue = digest->calc(ctx, Crypto::Digest::stringToAlgorithm(algorithm), dataToProcess);

        addDigestAuditAttrs(ctx, digestValue);

        opts.auditLog->logAction(ctx, V2_CALC_DIGEST_DESCR,
            {
                AUDIT_ATTR(CommonAttrs::DIGEST_ALGORITHM_ATTR, algorithm),
            });

        QJsonObject o;
        o["digest"] = QString(digestValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise sign(ApiV2Controller* handler, const ContextPtr& ctx, const ApiV2Controller::Opts& opts, const T& signer,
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
            qCDebug(log).noquote().nospace() << data->requestId << " <76e305bd> " << type << " sign: cert=" << cert
                                             << ", data=" << dataToProcess.size() << " bytes";
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);

        checkTwoFactor(
            ctx, opts.keyContainersService, opts.twoFactorService, QString("%1 подпись (V2)").arg(type), cert);

        QByteArray signatureValue;
        try {
            signatureValue = signer->sign(ctx, dataToProcess, cert);
        } catch (const std::exception&) {
            opts.signMetricsService->recordSignError(ctx, cert);
            throw;
        }

        auto digest
            = opts.provider->getDigest()->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, dataToProcess);
        addDigestAuditAttrs(ctx, digest);

        opts.auditLog->logAction(ctx, auditAction);

        QJsonObject o;
        o["signature"] = QString(signatureValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise verify(ApiV2Controller* handler, const ContextPtr& ctx, const ApiV2Controller::Opts& opts, const T& signer,
    const HttpDataPtr& data, const QString& type, Telemetry::Metrics::CounterPtr<uint64_t> counter,
    const Audit::ActionDescriptor& auditAction)
{
    return handler->handleAsync([handler, ctx, data, signer, type, counter, opts, auditAction]() {
        auto cert = handler->requireParameter(data, "cert").asString();
        auto signature = QByteArray::fromBase64(handler->requireParameter(data, "signature").asString().toUtf8());

        counter->inc({
            { "cert", cert },
        });

        auto dataToProcess = data->request->body();

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <fe08e507> Verify " << type
                                             << " sign: cert=" << cert << ", signature=" << signature.size() << " bytes"
                                             << ", data=" << dataToProcess.size() << " bytes";
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);

        auto valid = signer->verify(ctx, dataToProcess, signature, cert);

        auto digest
            = opts.provider->getDigest()->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, dataToProcess);
        addDigestAuditAttrs(ctx, digest);

        opts.auditLog->logAction(ctx, auditAction);

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise ApiV2Controller::rawSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, opts, opts.provider->getSigner(), data, "RAW", rawSignRequests, V2_RAW_SIGN_DESCR);
}

HttpPromise ApiV2Controller::rawSignVerify(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return verify(
        this, ctx, opts, opts.provider->getSigner(), data, "RAW", rawSignVerifyRequests, V2_RAW_SIGN_VERIFY_DESCR);
}

HttpPromise ApiV2Controller::cmsSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, opts, opts.provider->getCMSSigner(), data, "CMS", cmsSignRequests, V2_CMS_SIGN_DESCR);
}

HttpPromise ApiV2Controller::cmsSignVerify(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return verify(
        this, ctx, opts, opts.provider->getCMSSigner(), data, "CMS", cmsSignVerifyRequests, V2_CMS_SIGN_VERIFY_DESCR);
}

QString dateToStr(const QDateTime& dt) { return dt.toString(Qt::ISODate); }

HttpPromise ApiV2Controller::getCertInfo(HttpDataPtr data)
{
    auto fetcher = opts.provider->getCertInfoFetcher();
    return handleAsync([this, data, fetcher]() {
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

HttpPromise ApiV2Controller::xmlSign(HttpDataPtr data)
{
    return handleAsync([this, data]() {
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
                << data->requestId << " <77d628b9> XML sign: cert=" << cert << ", references=" << references
                << ", target=" << target << ", algorithm=" << algorithm << ", data=" << dataToProcess.size()
                << " bytes";
        }

        addKeyInfoAuditAttrs(ctx, opts.keyContainersService, cert);
        Crypto::addCertInfoAuditAttrs(ctx, opts.provider->getCertInfoFetcher(), cert);

        checkTwoFactor(ctx, opts.keyContainersService, opts.twoFactorService, "Подпись XML документа (V2)", cert);

        QByteArray signedContent;
        try {
            signedContent = opts.xmlSigner->sign(ctx, dataToProcess, references, target, cert, alg);
        } catch (const std::exception&) {
            opts.signMetricsService->recordSignError(ctx, cert);
            throw;
        }

        opts.auditLog->logAction(ctx, V2_XML_SIGN_DESCR,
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

HttpPromise ApiV2Controller::xmlSignVerify(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);
        validateContentType(data, *xmlContentTypes);

        auto xml = data->request->body();

        xmlSignVerifyRequests->inc();

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <2cb440b6> XML sign verify: xml=" << xml.size() << " bytes";
        }

        auto valid = opts.xmlSigner->verify(ctx, xml);

        opts.auditLog->logAction(ctx, V2_XML_SIGN_VERIFY_DESCR, {});

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}
