#include "http_client_tools.h"

#include <lib/core/std_tools.h>

#include "context.h"
#include "exception.h"
#include "http_tools.h"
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
        checkReplyForError(reply);
        return QtPromise::resolve(makeShared<HttpReply>(reply, nullptr));
    });
}

QVariant getJsonFromReply(HttpReply& reply)
{
    auto contentType = reply.header(QNetworkRequest::KnownHeaders::ContentTypeHeader).toString();
    if (!contentType.contains("application/json"))
        throw Core::InternalErrorException(QString("<55be56d2> Invalid content type: %1").arg(contentType));
    auto data = reply.readAll();
    return Core::Json::parseDocument(data).toVariant();
}

template <typename T>
QString httpHeadersToString(const T& requestOrReply, const QStringView& padding = u"  ")
{
    return requestOrReply.rawHeaderList() >> mapToVector([&](const QByteArray& name) {
        auto value = QString::fromUtf8(requestOrReply.rawHeader(name));
        return QString("%1%2: %3").arg(padding, QString::fromUtf8(name), value);
    }) >> joinToString("\n");
}

void logHttpRequest(const Logger& logger, const ContextPtr& ctx, const QString& uid,
    QNetworkAccessManager::Operation op, const QNetworkRequest& request, const QByteArray& data, int bodyMaxSize)
{
    const auto& headers = httpHeadersToString(request);

    QStringList body;
    if (!data.isEmpty()) {
        body.append(QString("\nBody (%1 bytes):").arg(data.size()));
        body.append(Core::limitStr(data, bodyMaxSize));
    }

    qCDebug(logger).noquote().nospace() << ctx << " " << uid << " HTTP request: " << qNetworkOperationToString(op)
                                        << " " << request.url().toString() << "\nHeaders:\n"
                                        << headers << body.join("\n");
}

void logHttpResponse(const Logger& logger, const ContextPtr& ctx, const QString& uid, HttpReply& reply)
{
    auto status = reply.attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const auto& headers = httpHeadersToString(reply);
    const auto& body = reply.readAll();
    qCDebug(logger).noquote().nospace() << ctx << " " << uid << " HTTP response:\nStatus: " << status << "\nHeaders:\n"
                                        << headers << "\nBody (" << body.size() << "  bytes):\n"
                                        << Core::limitStr(body);
}

void checkReplyForError(const QNetworkReply* reply)
{
    if (reply->error() != QNetworkReply::NetworkError::NoError) {
        auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        throw Core::InternalErrorException(QString("<944bca94> Network error: %1 (%2), request: %3 %4")
                .arg(reply->errorString(), QString::number(status), qNetworkOperationToString(reply->operation()),
                    reply->request().url().toString()));
    }
}

HttpReply::HttpReply(QNetworkReply* r, const QNetworkAccessManagerPtr& nam)
    : reply(std::shared_ptr<QNetworkReply>(r, [](auto r) { r->deleteLater(); }))
    , nam(nam)
{
}

QVariant HttpReply::attribute(QNetworkRequest::Attribute code) const { return reply->attribute(code); }

QList<QByteArray> HttpReply::rawHeaderList() const { return reply->rawHeaderList(); }

QVariant HttpReply::header(QNetworkRequest::KnownHeaders header) const { return reply->header(header); }

QByteArray HttpReply::rawHeader(const QByteArray& headerName) const { return reply->rawHeader(headerName); }

QByteArray HttpReply::readAll()
{
    if (!bodyRead) {
        body = reply->readAll();
        bodyRead = true;
    }
    return body;
}

void setBasicAuth(QNetworkRequest& r, const QString& username, const QString& password)
{
    auto value
        = QString("Basic %1").arg(QString::fromUtf8(QString("%1:%2").arg(username, password).toUtf8().toBase64()));
    r.setRawHeader("Authorization", value.toUtf8());
}
}
