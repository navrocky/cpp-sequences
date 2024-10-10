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
}
