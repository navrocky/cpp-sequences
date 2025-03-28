#include "logger_log_backend.h"

#include <lib/core/context.h>
#include <lib/core/logger.h>

CLASS_LOGGER(Audit::LoggerLogBackend)

namespace Audit {

LoggerLogBackend::LoggerLogBackend() { Core::logInit(log, "<0c272de7>", {}); }

void LoggerLogBackend::logAction(const ContextPtr& ctx, const Action& action)
{
    qCDebug(log).noquote() << ctx << "<7bb0610f> Audit action:"
                           << Core::logVars({
                                  LOG_VAR(action.id),
                                  LOG_VAR(action.name),
                                  LOG_VAR(action.userId),
                                  LOG_VAR(action.userLogin),
                                  LOG_VAR(action.userEmail),
                                  LOG_VAR(action.data),
                              });
}
}
