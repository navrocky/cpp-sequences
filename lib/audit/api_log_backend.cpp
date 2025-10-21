#include "api_log_backend.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QtConcurrent>

#include <lib/core/content_type.h>
#include <lib/core/context.h>
#include <lib/core/http_client_tools.h>
#include <lib/core/http_tools.h>
#include <lib/core/logger.h>
#include <lib/core/promise.h>

CLASS_LOGGER(Audit::ApiLogBackend)

using namespace Core;

namespace Audit {

ApiLogBackend::ApiLogBackend(Opts&& opts)
    : opts_(std::move(opts))
    , client(Core::SyncHttpClient::Opts {
          .logRequests = opts_.logRequests,
          .logResponses = opts_.logResponses,
      })
{
    Core::logInit(log, "<c47d3b70>",
        {
            LOG_VAR(opts_.baseUrl),
            LOG_VAR(opts_.basicAuthLogin),
            LOG_VAR(opts_.logRequests),
            LOG_VAR(opts_.logResponses),
        });
}

void ApiLogBackend::logAction(const ContextPtr& ctx, const Action& action)
{
    auto url = QUrl(Core::joinPath(opts_.baseUrl, "/api/v1/logs"));

    QJsonObject logObj;
    logObj["id"] = action.id;
    logObj["kind"] = action.name;
    logObj["user_uid"] = action.userId;
    logObj["user_login"] = action.userLogin;
    logObj["created_at"] = action.createdAt.toString(Qt::DateFormat::ISODate);
    logObj["extra"] = QJsonObject::fromVariantMap(action.data);

    QJsonObject o;
    o["log"] = logObj;

    auto json = QJsonDocument(o).toJson(QJsonDocument::JsonFormat::Compact);
    QNetworkRequest req(url);
    if (!opts_.basicAuthLogin.isEmpty()) {
        Core::setBasicAuth(req, opts_.basicAuthLogin, opts_.basicAuthPassword);
    }
    req.setHeader(QNetworkRequest::ContentTypeHeader, ContentType::APPLICATION_JSON_UTF8.toString());

    auto clientCopy = client;
    QtConcurrent::run([ctx, clientCopy, req, json] {
        try {
            clientCopy.post(ctx, req, json);
        } catch (const std::exception& e) {
            qCCritical(log).noquote() << ctx
                                      << "<4030c059> Error sending audit log record:" << Core::exceptionToString(e);
        }
    });
}

}
