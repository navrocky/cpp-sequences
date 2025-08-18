#pragma once

#include <lib/audit/definitions.h>
#include <lib/core/definitions.h>
#include <lib/core/types.h>
#include <lib/db/definitions.h>

#include "../service.h"
#include "definitions.h"

namespace TwoFactor {
namespace Kontur {

using namespace std::chrono_literals;

class Service : public TwoFactor::Service {
public:
    struct Opts {
        /// Домен пользователя, указанный при регистрации пользователя в Контур API
        QString domain;
        /// Пауза между проверками статуса уведомления
        int checkStatusDelayMsec = 1000;
        /// Таймаут на принятие оповещения пользователем
        int checkTimeoutMsec = 60000;
        /// Включена проверка по умолчанию
        bool verificationEnabledByDefault;

        ClientNNPtr client;
        DB::ConnectionNNPtr dbConnection;
        UserMappingRepositoryNNPtr userMappingRepo;
        Audit::LogNNPtr auditLog;
    };
    Service(Opts&& opts);

protected:
    bool verificationRequest(const ContextPtr& ctx, const RequestInfo& info) override;

private:
    /// Отображение локального userId на userId из Контур 2ФА
    Id mapUserId(const ContextPtr& ctx, Id localUserId);

    Opts opts_;
};
}
}
