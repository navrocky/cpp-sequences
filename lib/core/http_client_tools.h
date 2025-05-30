#pragma once

#include <memory>

#include <QNetworkReply>

#include "promise.h"

namespace Core {

using ReplyPtr = std::shared_ptr<QNetworkReply>;

QString qNetworkOperationToString(QNetworkAccessManager::Operation op);

Promise<ReplyPtr> promisify(QNetworkReply* reply);

QVariant getJsonFromReply(QNetworkReply* reply);

}
