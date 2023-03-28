#include "api_v2_controller.h"

#include <functional>

#include <QJsonObject>
#include <QLoggingCategory>
#include <QStringList>
#include <QtConcurrent>

#include <lib/core/exception.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>

namespace {
Q_LOGGING_CATEGORY(logger, "ApiV2Controller")
}

ApiV2Controller::ApiV2Controller(const Crypto::ProviderPtr& provider, RequestHandler* requestHandler, QObject* parent)
    : HttpController(requestHandler, parent)
    , provider(provider)
{
    addRoute(Method::POST, "^/v2/calc_digest$", this, &ApiV2Controller::calcDigest);
    addRoute(Method::POST, "^/v2/raw_sign$", this, &ApiV2Controller::rawSign);
    addRoute(Method::POST, "^/v2/raw_sign_verify$", this, &ApiV2Controller::rawSignVerify);
    addRoute(Method::POST, "^/v2/cms_sign$", this, &ApiV2Controller::cmsSign);
    addRoute(Method::POST, "^/v2/cms_sign_verify$", this, &ApiV2Controller::cmsSignVerify);
}

HttpPromise ApiV2Controller::calcDigest(HttpDataPtr data)
{
    auto digest = provider->getDigest();
    return handleAsync(data, [data, digest]() {
        auto algorithmName = requireParameter(data, "algorithm");
        auto dataToProcess = data->request->body();

        if (logger().isDebugEnabled()) {
            qCDebug(logger).noquote().nospace() << "<be87ef63> Calc digest: algorithm=" << algorithmName
                                                << ", data=" << dataToProcess.size() << " bytes";
        }

        auto digestValue = digest->calc(Crypto::Digest::stringToAlgorithm(algorithmName), dataToProcess);

        QJsonObject o;
        o["digest"] = QString(digestValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise sign(ApiV2Controller* handler, const T& signer, const HttpDataPtr& data, const QString& type)
{
    return handler->handleAsync(data, [handler, data, signer, type]() {
        auto certAlias = handler->requireParameter(data, "cert");
        auto dataToProcess = data->request->body();

        if (logger().isDebugEnabled()) {
            qCDebug(logger).noquote().nospace() << "<76e305bd> " << type << " sign: cert=" << certAlias
                                                << ", data=" << dataToProcess.size() << " bytes";
        }

        auto signatureValue = signer->sign(dataToProcess, certAlias);

        QJsonObject o;
        o["signature"] = QString(signatureValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

template <typename T>
HttpPromise verify(ApiV2Controller* handler, const T& signer, const HttpDataPtr& data, const QString& type)
{
    return handler->handleAsync(data, [handler, data, signer, type]() {
        auto certAlias = handler->requireParameter(data, "cert");
        if (certAlias.isEmpty())
            throw Core::Exception("<00659873> \"cert\" parameter required");

        auto signature = QByteArray::fromBase64(data->request->parameter("signature").toUtf8());
        if (signature.isEmpty())
            throw Core::Exception("<b9ae458b> \"signature\" parameter required");

        auto dataToProcess = data->request->body();

        if (logger().isDebugEnabled()) {
            qCDebug(logger).noquote().nospace() << "<fe08e507> Verify " << type << " sign: cert=" << certAlias
                                                << ", signature=" << dataToProcess.size() << " bytes"
                                                << ", data=" << dataToProcess.size() << " bytes";
        }

        auto valid = signer->verify(dataToProcess, signature, certAlias);

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise ApiV2Controller::rawSign(HttpDataPtr data) { return sign(this, provider->getSigner(), data, "RAW"); }

HttpPromise ApiV2Controller::rawSignVerify(HttpDataPtr data)
{
    return verify(this, provider->getSigner(), data, "RAW");
}

HttpPromise ApiV2Controller::cmsSign(HttpDataPtr data) { return sign(this, provider->getCMSSigner(), data, "CMS"); }

HttpPromise ApiV2Controller::cmsSignVerify(HttpDataPtr data)
{
    return verify(this, provider->getCMSSigner(), data, "CMS");
}
