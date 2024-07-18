#include "api_v2_controller.h"

#include <functional>

#include <QJsonObject>
#include <QLoggingCategory>
#include <QStringList>
#include <QtConcurrent>

#include <lib/core/exception.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/provider.h>
#include <lib/xml/signer.h>

namespace {
Q_LOGGING_CATEGORY(log, "ApiV2Controller")

XML::Signer::Algorithm algorithmFromStr(const QString& s)
{
    auto lowered = s.toLower();
    if (lowered == "xml_dsig")
        return XML::Signer::Algorithm::XMLDSig;
    if (lowered == "xml_dsig_smev")
        return XML::Signer::Algorithm::XMLDSigSmev;
    throw Core::IllegalArgumentException(QString("<33bc21a5> XML signing mode is not supported: $1").arg(s));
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

ApiV2Controller::ApiV2Controller(const Crypto::ProviderPtr& provider, const HTTP::RequestHandlerPtr& requestHandler,
    const XML::SignerPtr& xmlSigner, QObject* parent)
    : ApiController(requestHandler, parent)
    , provider(provider)
    , xmlSigner(xmlSigner)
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

    addRoute(Method::Post, "^/v2/calc_digest$", routeOpts, this, &ApiV2Controller::calcDigest);
    addRoute(Method::Post, "^/v2/raw_sign$", routeOpts, this, &ApiV2Controller::rawSign);
    addRoute(Method::Post, "^/v2/raw_sign_verify$", routeOpts, this, &ApiV2Controller::rawSignVerify);
    addRoute(Method::Post, "^/v2/cms_sign$", routeOpts, this, &ApiV2Controller::cmsSign);
    addRoute(Method::Post, "^/v2/cms_sign_verify$", routeOpts, this, &ApiV2Controller::cmsSignVerify);
    addRoute(Method::Post, "^/v2/xml_sign$", routeOpts, this, &ApiV2Controller::xmlSign);
    addRoute(Method::Post, "^/v2/xml_sign_verify$", routeOpts, this, &ApiV2Controller::xmlSignVerify);
    addRoute(Method::Get, "^/v2/get_cert_info$", routeOpts, this, &ApiV2Controller::getCertInfo);
}

HttpPromise ApiV2Controller::calcDigest(HttpDataPtr data)
{
    auto digest = provider->getDigest();
    return handleAsync([this, data, digest]() {
        auto ctx = getCtx(data);
        auto algorithmName = requireParameter(data, "algorithm").asString();
        auto dataToProcess = data->request->body();

        calcDigestRequests->inc({
            { "algorithm", algorithmName },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <be87ef63> Calc digest: algorithm=" << algorithmName
                << ", data=" << dataToProcess.size() << " bytes";
        }

        auto digestValue = digest->calc(ctx, Crypto::Digest::stringToAlgorithm(algorithmName), dataToProcess);

        QJsonObject o;
        o["digest"] = QString(digestValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise sign(ApiV2Controller* handler, const ContextPtr& ctx, const T& signer, const HttpDataPtr& data,
    const QString& type, Telemetry::Metrics::CounterPtr<uint64_t> counter)
{
    return handler->handleAsync([handler, ctx, data, signer, type, counter]() {
        auto certAlias = handler->requireParameter(data, "cert").asString();
        auto dataToProcess = data->request->body();

        counter->inc({
            { "cert", certAlias },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <76e305bd> " << type << " sign: cert=" << certAlias
                                             << ", data=" << dataToProcess.size() << " bytes";
        }

        auto signatureValue = signer->sign(ctx, dataToProcess, certAlias);

        QJsonObject o;
        o["signature"] = QString(signatureValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise verify(ApiV2Controller* handler, const ContextPtr& ctx, const T& signer, const HttpDataPtr& data,
    const QString& type, Telemetry::Metrics::CounterPtr<uint64_t> counter)
{
    return handler->handleAsync([handler, ctx, data, signer, type, counter]() {
        auto certAlias = handler->requireParameter(data, "cert").asString();
        auto signature = QByteArray::fromBase64(handler->requireParameter(data, "signature").asString().toUtf8());

        counter->inc({
            { "cert", certAlias },
        });

        auto dataToProcess = data->request->body();

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <fe08e507> Verify " << type << " sign: cert=" << certAlias
                << ", signature=" << dataToProcess.size() << " bytes"
                << ", data=" << dataToProcess.size() << " bytes";
        }

        auto valid = signer->verify(ctx, dataToProcess, signature, certAlias);

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise ApiV2Controller::rawSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, provider->getSigner(), data, "RAW", rawSignRequests);
}

HttpPromise ApiV2Controller::rawSignVerify(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return verify(this, ctx, provider->getSigner(), data, "RAW", rawSignVerifyRequests);
}

HttpPromise ApiV2Controller::cmsSign(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return sign(this, ctx, provider->getCMSSigner(), data, "CMS", cmsSignRequests);
}

HttpPromise ApiV2Controller::cmsSignVerify(HttpDataPtr data)
{
    auto ctx = getCtx(data);
    return verify(this, ctx, provider->getCMSSigner(), data, "CMS", cmsSignVerifyRequests);
}

QString dateToStr(const QDateTime& dt) { return dt.toString(Qt::ISODate); }

HttpPromise ApiV2Controller::getCertInfo(HttpDataPtr data)
{
    auto fetcher = provider->getCertInfoFetcher();
    return handleAsync([this, data, fetcher]() {
        auto ctx = getCtx(data);
        auto certAlias = requireParameter(data, "cert").asString();

        getCertRequests->inc({
            { "cert", certAlias },
        });

        auto info = fetcher->get(ctx, certAlias);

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
        auto certAlias = requireParameter(data, "cert").asString();
        auto algorithmStr = requireParameter(data, "algorithm").asString();
        auto dataToProcess = data->request->body();

        auto algorithm = algorithmFromStr(algorithmStr);

        xmlSignRequests->inc({
            { "cert", certAlias },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <77d628b9> XML sign: cert=" << certAlias << ", references=" << references
                << ", target=" << target << ", algorithm=" << algorithmStr << ", data=" << dataToProcess.size()
                << " bytes";
        }

        auto signedContent = xmlSigner->sign(ctx, dataToProcess, references, target, certAlias, algorithm);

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

        auto valid = xmlSigner->verify(ctx, xml);

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}
