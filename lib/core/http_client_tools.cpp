#include "http_client_tools.h"

#include "context.h"
#include "exception.h"
#include "json_tools.h"

namespace Core {

QString qNetworkOperationToString(QNetworkAccessManager::Operation op)
{
    switch (op) {
        case QNetworkAccessManager::Operation::GetOperation:
            return "GET";
        case QNetworkAccessManager::Operation::HeadOperation:
            return "HEAD";
        case QNetworkAccessManager::Operation::PostOperation:
            return "POST";
        case QNetworkAccessManager::Operation::PutOperation:
            return "PUT";
        case QNetworkAccessManager::Operation::DeleteOperation:
            return "DELETE";
        case QNetworkAccessManager::Operation::CustomOperation:
            return "CUSTOM";
        case QNetworkAccessManager::Operation::UnknownOperation:
            return "UNKNOWN";
    }
    throw Core::InternalErrorException("<13a2a178>");
}

Promise<ReplyPtr> promisify(QNetworkReply* reply)
{
    return QtPromise::connect(reply, &QNetworkReply::finished).then([reply]() {
        if (reply->error() != QNetworkReply::NetworkError::NoError) {
            auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            throw Core::InternalErrorException(QString("<944bca94> Network error: %1 (%2), request: %3 %4")
                    .arg(reply->errorString(), QString::number(status), qNetworkOperationToString(reply->operation()),
                        reply->request().url().toString()));
        }
        return QtPromise::resolve(ReplyPtr(reply, [](auto r) { r->deleteLater(); }));
    });
}

QVariant getJsonFromReply(QNetworkReply* reply)
{
    auto contentType = reply->header(QNetworkRequest::KnownHeaders::ContentTypeHeader).toString();
    if (!contentType.contains("application/json"))
        throw Core::InternalErrorException(QString("<55be56d2> Invalid content type: %1").arg(contentType));

    auto data = reply->readAll();

    return Core::Json::parseDocument(data).toVariant();
}

void logHttpRequest(const Logger& logger, const ContextPtr& ctx, const QString& uid,
    QNetworkAccessManager::Operation op, const QNetworkRequest& request)
{
    qCDebug(logger).noquote() << ctx << uid << "HTTP request:" << qNetworkOperationToString(op)
                              << request.url().toString();
}

void logHttpResponse(const Logger& logger, const ContextPtr& ctx, const QString& uid, const QNetworkReply& reply)
{
    auto status = reply.attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    qCDebug(logger).noquote().nospace() << ctx << " " << uid << " HTTP response (status=" << status << ")";
}
}
