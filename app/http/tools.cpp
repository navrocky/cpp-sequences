#include "tools.h"

#include <lib/3rdparty/http-server/httpRequest.h>
#include <lib/core/exception.h>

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

}
