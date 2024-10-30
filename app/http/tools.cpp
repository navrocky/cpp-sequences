#include "tools.h"

#include <lib/3rdparty/http-server/httpRequest.h>
#include <lib/core/exception.h>
#include <lib/core/json_tools.h>

#include "parameters.h"

namespace HTTP {

ContextPtr getCtx(const HttpDataPtr& data) { return data->state["context"].value<ContextPtr>(); }

void setCtx(const HttpDataPtr& data, const ContextPtr& ctx) { data->state["context"] = QVariant::fromValue(ctx); }

Paging pagingFromGetRequest(const HttpDataPtr& data)
{
    return Paging {
        .from = OptionalParameter(data, "from").asInt(0),
        .limit = OptionalParameter(data, "limit").asInt(-1),
    };
}

QJsonDocument parseJsonBody(const HttpRequestPtr& request)
{
    checkRequestContentType(request, Core::ContentType::APPLICATION_JSON);
    return Core::Json::parseDocument(request->body());
}

void checkRequestContentType(const HttpRequestPtr& request, const Core::ContentType& contentType)
{
    QString actualContentType;
    if (!request->header("Content-Type", &actualContentType))
        throw Core::IllegalArgumentException(
            QString("<1c9785d1> Expected content type: %1").arg(contentType.toString()));
    if (Core::ContentType(actualContentType) != contentType)
        throw Core::IllegalArgumentException(QString("<2d411f08> Unexpected content type: %1").arg(actualContentType));
}

QString readFile(const QString& name)
{
    QFile f(name);
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException(QString("<6e95c5ce> Cannot open file: %1").arg(name));
    return QString::fromUtf8(f.readAll());
}

QString getBasePath(HttpDataPtr data, const QString& configuredBasePath)
{
    auto request = data->request;
    auto requestPath = request->uri().path();

    QString forwardedPath;
    if (request->header("X-Forwarded-Path", &forwardedPath)) {
        if (!configuredBasePath.isEmpty())
            throw Core::InternalErrorException(
                "<b96f96c1> Using of custom basePath and X-Forwarded-Path is unsupported");
        if (forwardedPath.endsWith(requestPath)) {
            return forwardedPath.left(forwardedPath.size() - requestPath.size());
        } else {
            throw Core::IllegalArgumentException(
                QString("<dd828761> Cannot suggest base path for X-Forwarded-Path=\"%1\" and requestPath=\"%2\"")
                    .arg(forwardedPath, requestPath));
        }
    }

    return configuredBasePath;
}

QString removeBasePath(const QString& url, const QString& basePath)
{
    if (!url.startsWith(basePath))
        return url;
    QString res = url.right(url.size() - basePath.size());
    if (!res.startsWith("/"))
        res += "/";
    return res;
}
}
