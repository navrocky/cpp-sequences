#pragma once

#include <vector>

#include <QDateTime>
#include <QString>
#include <QVariantMap>

#include <lib/core/definitions.h>
#include <lib/core/id_generator.h>

#include "definitions.h"

namespace Audit {

struct Action {
    QString id;
    QDateTime createdAt;
    QString kind;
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

class Log {
public:
    struct Opts {
        Core::IdGeneratorNNPtr idGenerator;
        std::vector<LogBackendPtr> backends;
    };

    Log(Opts&& opts);

    void logAction(const ContextPtr& ctx, const QString& kind, const QVariantMap& data = QVariantMap());

private:
    Opts opts;
};

}
