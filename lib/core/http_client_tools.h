#pragma once

#include <memory>

#include <QNetworkReply>

#include "definitions.h"
#include "logger.h"
#include "promise.h"

namespace Core {

using ReplyPtr = std::shared_ptr<QNetworkReply>;

QString qNetworkOperationToString(QNetworkAccessManager::Operation op);

void logHttpRequest(const Logger& logger, const ContextPtr& ctx, const QString& uid,
    QNetworkAccessManager::Operation op, const QNetworkRequest& request);
void logHttpResponse(const Logger& logger, const ContextPtr& ctx, const QString& uid, const QNetworkReply& reply);

Promise<ReplyPtr> promisify(QNetworkReply* reply);

QVariant getJsonFromReply(QNetworkReply* reply);

}
