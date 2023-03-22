#include "request_handler.h"

#include <functional>

#include <QJsonObject>
#include <QLoggingCategory>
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

HttpPromise handleAsync(HttpDataPtr data, const std::function<HttpDataPtr()>& block)
{
    static QRegularExpression re("\\s*<([0-9a-f]+)>\\s*");
    return QtPromise::resolve(QtConcurrent::run([data, block]() {
        try {
            return block();
        } catch (const std::exception& e) {
            auto message = QString::fromUtf8(e.what());
            QString uid;

            auto match = re.match(message);
            if (match.hasMatch()) {
                uid = match.captured(1);
                message.remove(match.capturedStart(0), match.capturedLength(0));
            }

            QJsonObject o;
            o["error"] = message;
            o["error_uid"] = uid;
            data->response->setStatus(HttpStatus::InternalServerError, QJsonDocument(o));
            return data;
        }
    }));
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
    return handleAsync(data, [data, digest]() {
        throw Core::Exception("<c11e8252> Error");
        //        throw std::runtime_error("<c11e8252> Error");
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
    });
}

template <typename T> HttpPromise sign(const T& signer, const HttpDataPtr& data, const QString& type)
{
    return handleAsync(data, [data, signer, type]() {
        auto certAlias = data->request->parameter("cert");
        if (certAlias.isEmpty())
            throw Core::Exception("<5ea3c122> \"cert\" parameter required");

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

template <typename T> HttpPromise verify(const T& signer, const HttpDataPtr& data, const QString& type)
{
    return  handleAsync(data, [data, signer, type]() {
        auto certAlias = data->request->parameter("cert");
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

HttpPromise RequestHandler::handleV2RawSign(HttpDataPtr data) { return sign(provider->getSigner(), data, "RAW"); }

HttpPromise RequestHandler::handleV2RawSignVerify(HttpDataPtr data)
{
    return verify(provider->getSigner(), data, "RAW");
}

HttpPromise RequestHandler::handleV2CMSSign(HttpDataPtr data) { return sign(provider->getCMSSigner(), data, "CMS"); }

HttpPromise RequestHandler::handleV2SMCSignVerify(HttpDataPtr data)
{
    return verify(provider->getCMSSigner(), data, "CMS");
}
