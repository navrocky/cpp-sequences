#pragma once

#include <QLoggingCategory>

#define CLASS_LOGGER(fullQualifiedClassName)         \
    namespace {                                      \
    Q_LOGGING_CATEGORY(log, #fullQualifiedClassName) \
    }
