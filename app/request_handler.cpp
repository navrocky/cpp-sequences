#include "request_handler.h"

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
Q_LOGGING_CATEGORY(logger, "RequestHandler")

}

RequestHandler::RequestHandler(const Crypto::ProviderPtr& provider)
    : provider(provider)
{
    router.addRoute("POST", "^/v2/calc_digest$", this, &RequestHandler::handleV2CalcDigest);
    router.addRoute("POST", "^/v2/raw_sign$", this, &RequestHandler::handleV2RawSign);
    router.addRoute("POST", "^/v2/raw_sign_verify$", this, &RequestHandler::handleV2RawSignVerify);
    router.addRoute("POST", "^/v2/cms_sign$", this, &RequestHandler::handleV2CMSSign);
    router.addRoute("POST", "^/v2/cms_sign_verify$", this, &RequestHandler::handleV2SMCSignVerify);
}

HttpPromise RequestHandler::handleV2CalcDigest(HttpDataPtr data)
{
    auto digest = provider->getDigest();
    return handleAsync(data, [this, data, digest]() {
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
HttpPromise sign(BaseRequestHandler* handler, const T& signer, const HttpDataPtr& data, const QString& type)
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
HttpPromise verify(BaseRequestHandler* handler, const T& signer, const HttpDataPtr& data, const QString& type)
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

HttpPromise RequestHandler::handleV2RawSign(HttpDataPtr data) { return sign(this, provider->getSigner(), data, "RAW"); }

HttpPromise RequestHandler::handleV2RawSignVerify(HttpDataPtr data)
{
    return verify(this, provider->getSigner(), data, "RAW");
}

HttpPromise RequestHandler::handleV2CMSSign(HttpDataPtr data)
{
    return sign(this, provider->getCMSSigner(), data, "CMS");
}

HttpPromise RequestHandler::handleV2SMCSignVerify(HttpDataPtr data)
{
    return verify(this, provider->getCMSSigner(), data, "CMS");
}
