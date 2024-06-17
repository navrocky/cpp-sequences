#include "tools.h"

namespace HTTP {

ContextPtr getCtx(const HttpDataPtr& data) { return data->state["context"].value<ContextPtr>(); }

void setCtx(const HttpDataPtr& data, const ContextPtr& ctx) { data->state["context"] = QVariant::fromValue(ctx); }

}
