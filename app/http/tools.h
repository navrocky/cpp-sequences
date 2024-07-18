#pragma once

#include <lib/3rdparty/http-server/const.h>

#include <lib/core/context.h>

namespace HTTP {

ContextPtr getCtx(const HttpDataPtr& data);
void setCtx(const HttpDataPtr& data, const ContextPtr& ctx);

Paging pagingFromGetRequest(const HttpDataPtr& data);

}

