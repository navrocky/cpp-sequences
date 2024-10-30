#pragma once

#include <lib/3rdparty/http-server/const.h>

#include <lib/core/content_type.h>
#include <lib/core/context.h>
#include <lib/core/paging.h>

namespace HTTP {

ContextPtr getCtx(const HttpDataPtr& data);
void setCtx(const HttpDataPtr& data, const ContextPtr& ctx);

Paging pagingFromGetRequest(const HttpDataPtr& data);

void checkRequestContentType(const HttpRequestPtr& data, const Core::ContentType& contentType);
QJsonDocument parseJsonBody(const HttpRequestPtr& request);

QString readFile(const QString& name);

QString getBasePath(HttpDataPtr data, const QString& configuredBasePath);
QString removeBasePath(const QString& url, const QString& basePath);

}
