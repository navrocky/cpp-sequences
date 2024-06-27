#include "api_v1_controller.h"

#include <QLoggingCategory>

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
Q_LOGGING_CATEGORY(log, "ApiV1Controller")
}

ApiV1Controller::ApiV1Controller(const Crypto::ProviderPtr& provider, const RequestHandlerPtr& requestHandler,
    const XML::SignerPtr& xmlSigner, QObject* parent)
    : ApiController(requestHandler, parent)
    , provider(provider)
    , xmlSigner(xmlSigner)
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
    RequestHandler::RouteOpts routeOpts = { .protectedMethod = true, .heavy = true };

    addRoute(Method::Post, "^/raw$", routeOpts, this, &ApiV1Controller::rawSign);
    addRoute(Method::Post, "^/smime$", routeOpts, this, &ApiV1Controller::smimeSign);
    addRoute(Method::Post, "^/verify_raw$", routeOpts, this, &ApiV1Controller::rawSignVerify);
    addRoute(Method::Post, "^/calc_cert_digest$", routeOpts, this, &ApiV1Controller::calcCertDigest);
    addRoute(Method::Post, "^/xmldsig$", routeOpts, this, &ApiV1Controller::xmlDSig);
}

QString ApiV1Controller::requireStrParameter(const HttpDataPtr& data, const QString& name) const
{
    auto v = data->request->formFile(name);
    if (!v.isEmpty()) {
        if (v[v.length() - 1] == '\r')
            v = v.chopped(1);
        return v;
    }
    return requireParameter(data, name);
}

QByteArray ApiV1Controller::requireDataParameter(const HttpDataPtr& data, const QString& name) const
{
    auto f = data->request->formField(name);
    if (f.file)
        return f.file->readAll();
    auto param = requireStrParameter(data, name);
    return param.toUtf8();
}

template <typename T>
HttpPromise sign(ApiV1Controller* handler, const Crypto::ProviderPtr& provider, const T& signer,
    const HttpDataPtr& data, const QString& type, Telemetry::Metrics::CounterPtr<uint64_t> counter)
{
    return handler->handleAsync([handler, data, provider, signer, type, counter]() {
        auto certAlias = handler->requireStrParameter(data, "cert").trimmed();
        auto content = handler->requireDataParameter(data, "content");

        counter->inc({
            { "cert", certAlias },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace() << data->requestId << " <03747aff> " << type << " sign: cert=" << certAlias
                                             << ", data=" << content.size() << " bytes";
        }

        auto signatureValue = signer->sign(data->requestId, content, certAlias);

        auto certInfo = provider->getCertInfoFetcher()->get(data->requestId, certAlias);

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
    return sign(this, provider, provider->getSigner(), data, "RAW", rawSignRequests);
}

HttpPromise ApiV1Controller::smimeSign(HttpDataPtr data)
{
    return sign(this, provider, provider->getCMSSigner(), data, "SMIME", smimeSignRequests);
}

HttpPromise ApiV1Controller::rawSignVerify(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto certAlias = requireStrParameter(data, "cert").trimmed();
        auto signatureBase64 = requireStrParameter(data, "signature");
        auto signature = QByteArray::fromBase64(signatureBase64.toUtf8());
        auto content = requireDataParameter(data, "content");

        rawSignVerifyRequests->inc({
            { "cert", certAlias },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <fd7b180d> Verify RAW signature: cert=" << certAlias
                << ", signature=" << signatureBase64 << ", content=" << content.size() << " bytes";
        }

        auto valid = provider->getSigner()->verify(data->requestId, content, signature, certAlias);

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
        auto certAlias = requireStrParameter(data, "cert");
        auto algorithm = requireStrParameter(data, "algorithm");

        calcCertDigestRequests->inc({
            { "cert", certAlias },
            { "algorithm", algorithm },
        });

        if (log().isDebugEnabled()) {
            qCDebug(log).noquote().nospace()
                << data->requestId << " <7984f18e> Calc cert digest sign: cert=" << certAlias
                << ", algorithm=" << algorithm;
        }

        auto certBody = provider->getCertInfoFetcher()->get(data->requestId, certAlias).body;
        auto digest = provider->getDigest()->calc(data->requestId, strToDigestAlg(algorithm), certBody);

        QJsonObject o;
        o["digest"] = QString(digest.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise ApiV1Controller::xmlDSig(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto content = requireDataParameter(data, "content");
        auto references = requireStrParameter(data, "references");
        auto target = requireStrParameter(data, "target");
        auto cert = requireStrParameter(data, "cert");

        calcCertDigestRequests->inc({
            { "cert", cert },
        });

        auto signedContent
            = xmlSigner->sign(data->requestId, content, references, target, cert, XML::Signer::Algorithm::XMLDSigSmev);

        QJsonObject o;
        o["signed_content"] = QString::fromUtf8(signedContent);
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}
