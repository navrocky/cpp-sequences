#pragma once

#include "log.h"

namespace Audit {

class LoggerLogBackend : public LogBackend {
public:
    LoggerLogBackend();
    void logAction(const ContextPtr& ctx, const Action& action) override;
};
}
