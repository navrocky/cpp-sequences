#pragma once

#include <memory>

#include <QNetworkReply>

#include "definitions.h"
#include "logger.h"
#include "promise.h"

namespace Core {

using QNetworkAccessManagerPtr = std::shared_ptr<QNetworkAccessManager>;

class HttpReply {
public:
    /**
     *  @param nam - держит NetworkAccessManager до завершения работы с ответом
     */
    HttpReply(QNetworkReply* reply, const QNetworkAccessManagerPtr& nam);

    QVariant attribute(QNetworkRequest::Attribute code) const;
    QList<QByteArray> rawHeaderList() const;
    QVariant header(QNetworkRequest::KnownHeaders header) const;
    QByteArray rawHeader(const QByteArray& headerName) const;
    QByteArray readAll();

private:
    std::shared_ptr<QNetworkReply> reply;
    QNetworkAccessManagerPtr nam;
    bool bodyRead = false;
    QByteArray body;
};

using ReplyPtr = std::shared_ptr<HttpReply>;

QString qNetworkOperationToString(QNetworkAccessManager::Operation op);

void logHttpRequest(const Logger& logger,
                    const ContextPtr& ctx,
                    const QString& uid,
                    QNetworkAccessManager::Operation op,
                    const QNetworkRequest& request,
                    const QByteArray& data,
                    int bodyMaxSize);
void logHttpResponse(const Logger& logger, const ContextPtr& ctx, const QString& uid, HttpReply& reply);

void checkReplyForError(const QNetworkReply* reply);
Promise<ReplyPtr> promisify(QNetworkReply* reply);

QVariant getJsonFromReply(HttpReply& reply);

void setBasicAuth(QNetworkRequest& r, const QString& username, const QString& password);

}
