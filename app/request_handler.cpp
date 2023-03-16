#include "request_handler.h"

#include <QJsonObject>
#include <QLoggingCategory>
#include <QtConcurrent>

#include <lib/core/exception.h>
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
}

HttpPromise RequestHandler::handle(HttpDataPtr data)
{
    bool foundRoute;
    HttpPromise promise = router.route(data, &foundRoute);
    if (foundRoute)
        return promise;
    return handleNotFound(data);
}

HttpPromise RequestHandler::handleNotFound(HttpDataPtr data)
{
    QString page = "<html><head></head><body><h1>Page not found</h1></body></html>";
    data->response->setStatus(HttpStatus::NotFound, page, "text/html");
    return HttpPromise::resolve(data);
}

HttpPromise RequestHandler::handleV2CalcDigest(HttpDataPtr data)
{
    auto digest = provider->getDigest();
    return QtPromise::resolve(QtConcurrent::run([data, digest]() {
        auto algorithmName = data->request->parameter("algorithm");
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
    }));
}

HttpPromise RequestHandler::handleV2RawSign(HttpDataPtr data)
{
    auto signer = provider->getSigner();
    return QtPromise::resolve(QtConcurrent::run([data, signer]() {
        auto certAlias = data->request->parameter("cert");
        if (certAlias.isEmpty())
            throw Core::Exception("<5ea3c122> cert parameter required");

        auto dataToProcess = data->request->body();

        if (logger().isDebugEnabled()) {
            qCDebug(logger).noquote().nospace()
                << "<76e305bd> RAW sign: cert=" << certAlias << ", data=" << dataToProcess.size() << " bytes";
        }

        auto signatureValue = signer->sign(dataToProcess, certAlias);

        QJsonObject o;
        o["signature"] = QString(signatureValue.toBase64());
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    }));
}

HttpPromise RequestHandler::handleV2RawSignVerify(HttpDataPtr data)
{
    auto signer = provider->getSigner();
    return QtPromise::resolve(QtConcurrent::run([data, signer]() {
        auto certAlias = data->request->parameter("cert");
        if (certAlias.isEmpty())
            throw Core::Exception("<5ea3c122> cert parameter required");

        auto signature = QByteArray::fromBase64(data->request->parameter("signature").toUtf8());
        if (signature.isEmpty())
            throw Core::Exception("<b9ae458b> signature parameter required");

        auto dataToProcess = data->request->body();

        if (logger().isDebugEnabled()) {
            qCDebug(logger).noquote().nospace() << "<fe08e507> Verify RAW sign: cert=" << certAlias
                                                << ", signature=" << dataToProcess.size() << " bytes"
                                                << ", data=" << dataToProcess.size() << " bytes";
        }

        auto valid = signer->verify(dataToProcess, signature, certAlias);

        QJsonObject o;
        o["valid"] = valid;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    }));
}
