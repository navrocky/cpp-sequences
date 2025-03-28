#pragma once

#include <optional>
#include <vector>

#include <QDateTime>
#include <QString>
#include <QVariantMap>

#include <lib/core/definitions.h>
#include <lib/core/id_generator.h>

#include "action_descriptor.h"
#include "definitions.h"

namespace Audit {

struct Action {
    QString id;
    QDateTime createdAt;
    QString name;
    QString userId;
    QString userLogin;
    QString userEmail;
    QVariantMap data;
};

class LogBackend {
public:
    virtual ~LogBackend();
    virtual void logAction(const ContextPtr& ctx, const Action& action) = 0;
};

inline QVariant valueToQVariant(size_t v) { return QVariant::fromValue((unsigned int)v); }

template <typename T>
inline QVariant valueToQVariant(const std::optional<T>& v)
{
    return v.has_value() ? v.value() : QVariant();
}

template <typename T>
QVariant valueToQVariant(const T& v)
{
    return QVariant::fromValue(v);
}

#define AUDIT_ATTR(ATTR_DESCR, VALUE) { ATTR_DESCR.name, Audit::valueToQVariant(VALUE) }

class Log {
public:
    struct Opts {
        Core::IdGeneratorNNPtr idGenerator;
        std::vector<LogBackendPtr> backends;
        std::vector<ActionDescriptor> validActions;
    };

    Log(Opts&& opts);

    void logAction(const ContextPtr& ctx, const ActionDescriptor& descr, const QVariantMap& data = QVariantMap());

private:
    Opts opts;
};

QVariantMap getAttrsFromContext(const ContextPtr& ctx);
void addAttrsToContext(const ContextPtr& ctx, const QVariantMap& data);

}
