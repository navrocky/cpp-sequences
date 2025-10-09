#pragma once

#include <QVariantMap>

#include <lib/core/definitions.h>
#include <lib/core/promise.h>

#include "definitions.h"

namespace TwoFactor {

class Service {
public:
    Service(bool enabledByDefault);
    virtual ~Service();

    /// Информация о запросе на верификацию
    struct RequestInfo {
        /// Наименование операции, на которую запрашивается разрешение
        QString operation;
        /// Дополнительная информация об операции, на которую запрашивается разрешение
        QVariantMap additionalInfo;
    };

    /**
     * Запросить подтверждение операции и кинуть исключение Forbidden если операция не разрешена
     *
     * @throws Core::ForbiddenException
     */
    void verificationRequestAndThrow(const ContextPtr& ctx, UsageMode mode, const RequestInfo& info = {});

protected:
    /**
     *  Запросить подтверждение операции
     *
     *  @return true - если пользователь принял запрос, false - если отклонил
     */
    virtual bool verificationRequest(const ContextPtr& ctx, const RequestInfo& info = {}) = 0;

private:
    bool enabledByDefault;
};

}
