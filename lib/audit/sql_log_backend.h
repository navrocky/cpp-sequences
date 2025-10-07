#pragma once

#include <lib/db/definitions.h>

#include "log.h"

namespace Audit {

class SqlLogBackend : public LogBackend {
public:
    struct Opts {
        DB::ConnectionNNPtr dbConnection;
        QString tableName;
    };

    SqlLogBackend(Opts&& opts);

    void logAction(const ContextPtr& ctx, const Action& action) override;

private:
    Opts opts_;
};
}
