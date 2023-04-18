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

namespace {
Q_LOGGING_CATEGORY(log, "ApiV2Controller")
}

ApiV2Controller::ApiV2Controller(
    const Crypto::ProviderPtr& provider, const RequestHandlerPtr& requestHandler, QObject* parent)
    : ApiController(requestHandler, parent)
    , provider(provider)
    , calcDigestRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_calc_digest_requests", tr("API V2: Number of calc digest requests")))
    , rawSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_raw_sign_requests", tr("API V2: Number of raw sign requests")))
    , rawSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_raw_sign_verify_requests", tr("API V2: Number of raw sign verify requests")))
    , cmsSignRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_cms_sign_requests", tr("API V2: Number of CMS sign requests")))
    , cmsSignVerifyRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_cms_sign_verify_requests", tr("API V2: Number of cms sign verify requests")))
    , getCertRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v2_get_cert_requests", tr("API V2: Number of get certificate requests")))
{
    addRoute(Method::Post, "^/v2/calc_digest$", this, &ApiV2Controller::calcDigest);
    addRoute(Method::Post, "^/v2/raw_sign$", this, &ApiV2Controller::rawSign);
    addRoute(Method::Post, "^/v2/raw_sign_verify$", this, &ApiV2Controller::rawSignVerify);
    addRoute(Method::Post, "^/v2/cms_sign$", this, &ApiV2Controller::cmsSign);
    addRoute(Method::Post, "^/v2/cms_sign_verify$", this, &ApiV2Controller::cmsSignVerify);
    addRoute(Method::Get, "^/v2/get_cert$", this, &ApiV2Controller::getCert);
}

HttpPromise ApiV2Controller::calcDigest(HttpDataPtr data)
{
    auto digest = provider->getDigest();
    return handleAsync([this, data, digest]() {
        auto algorithmName = requireParameter(data, "algorithm");
        auto dataToProcess = data->request->body();

        calcDigestRequests->inc({
            { "algorithm", algorithmName },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <be87ef63> Calc digest: algorithm=" << algorithmName
                << ", data=" << dataToProcess.size() << " bytes";
        }

        auto digestValue
            = digest->calc(data->requestId, Crypto::Digest::stringToAlgorithm(algorithmName), dataToProcess);

        QJsonObject o;
        o["digest"] = QString(digestValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise sign(ApiV2Controller* handler, const T& signer, const HttpDataPtr& data, const QString& type,
    Telemetry::Metrics::CounterPtr<uint64_t> counter)
{
    return handler->handleAsync([handler, data, signer, type, counter]() {
        auto certAlias = handler->requireParameter(data, "cert");
        auto dataToProcess = data->request->body();

        counter->inc({
            { "cert", certAlias },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <76e305bd> " << type << " sign: cert=" << certAlias
                                             << ", data=" << dataToProcess.size() << " bytes";
        }

        auto signatureValue = signer->sign(data->requestId, dataToProcess, certAlias);

        QJsonObject o;
        o["signature"] = QString(signatureValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise verify(ApiV2Controller* handler, const T& signer, const HttpDataPtr& data, const QString& type,
    Telemetry::Metrics::CounterPtr<uint64_t> counter)
{
    return handler->handleAsync([handler, data, signer, type, counter]() {
        auto certAlias = handler->requireParameter(data, "cert");
        auto signature = QByteArray::fromBase64(handler->requireParameter(data, "signature").toUtf8());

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

        auto valid = signer->verify(data->requestId, dataToProcess, signature, certAlias);

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise ApiV2Controller::rawSign(HttpDataPtr data)
{
    return sign(this, provider->getSigner(), data, "RAW", rawSignRequests);
}

HttpPromise ApiV2Controller::rawSignVerify(HttpDataPtr data)
{
    return verify(this, provider->getSigner(), data, "RAW", rawSignVerifyRequests);
}

HttpPromise ApiV2Controller::cmsSign(HttpDataPtr data)
{
    return sign(this, provider->getCMSSigner(), data, "CMS", cmsSignRequests);
}

HttpPromise ApiV2Controller::cmsSignVerify(HttpDataPtr data)
{
    return verify(this, provider->getCMSSigner(), data, "CMS", cmsSignVerifyRequests);
}

QString dateToStr(const QDateTime& dt) { return dt.toString(Qt::ISODate); }

HttpPromise ApiV2Controller::getCert(HttpDataPtr data)
{
    auto fetcher = provider->getCertInfoFetcher();
    return handleAsync([this, data, fetcher]() {
        auto certAlias = requireParameter(data, "cert");

        getCertRequests->inc({
            { "cert", certAlias },
        });

        auto info = fetcher->get(data->requestId, certAlias);

        auto reversedSerial = info.serial;
        std::reverse(reversedSerial.begin(), reversedSerial.end());

        QJsonObject o;
        o["body"] = QString::fromUtf8(info.body.toBase64());
        o["serial"] = QString::fromUtf8(reversedSerial.toHex());
        o["issuer"] = info.issuer;
        o["subject"] = info.subject;
        o["notBefore"] = dateToStr(info.notBefore);
        o["notAfter"] = dateToStr(info.notAfter);
        o["signatureAlgOid"] = info.signatureAlgOid;

        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));

        return data;
    });
}
