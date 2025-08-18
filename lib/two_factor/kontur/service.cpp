// clazy:excludeall=non-pod-global-static
#include "service.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>

#include <lib/audit/action_descriptor.h>
#include <lib/audit/log.h>
#include <lib/core/class_logger.h>
#include <lib/core/context.h>
#include <lib/core/http_client.h>
#include <lib/core/http_client_tools.h>
#include <lib/core/logger.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/requests_watch_dog.h>
#include <lib/db/connection.h>

#include "client.h"
#include "user_mapping_repository.h"

CLASS_LOGGER(TwoFactor::Kontur::Service)

using namespace Core;

namespace TwoFactor {
namespace Kontur {

namespace {
AUDIT_DEFINE_ACTION(TWOFA_VERIFICATION_REQUEST, "Контур 2ФА: Запрос подтверждения операции")
AUDIT_DEFINE_ATTR(OPERATION, "Операция", Audit::AttrType::STRING)
AUDIT_DEFINE_ATTR(ADDITIONAL_INFO, "Дополнительная информация", Audit::AttrType::OBJECT)
AUDIT_DEFINE_ATTR(RESULT, "Результат подтверждения", Audit::AttrType::STRING)
AUDIT_DEFINE_ATTR(ERROR_MESSAGE, "Ошибка", Audit::AttrType::STRING)
}

Service::Service(Opts&& opts)
    : TwoFactor::Service(opts.verificationEnabledByDefault)
    , opts_(std::move(opts))
{
    Core::logInit(log, "<b43072ac>",
        {
            LOG_VAR(opts_.domain),
            LOG_VAR(opts_.checkStatusDelayMsec),
            LOG_VAR(opts_.checkTimeoutMsec),
            LOG_VAR(opts_.verificationEnabledByDefault),
        });
}

bool Service::verificationRequest(const ContextPtr& ctx, const RequestInfo& info)
{
    auto userId = ctx->userInfo->id;
    auto timeoutTime = QDateTime::currentDateTime().addMSecs(opts_.checkTimeoutMsec);
    try {

        // Запрашиваем ID пользователя в Контур
        auto konturUserId = mapUserId(ctx, userId);

        // Отправляем уведомление на мобильное устройство
        auto verificationResponse = opts_.client->execNotificationVerification(ctx, konturUserId);

        // Периодически проверяем статус операции
        Client::VerificationStatusResponse statusResponse;

        while (true) {
            if (QDateTime::currentDateTime() > timeoutTime)
                throw Core::TimeoutException(
                    QString("<a4d30e22> Verification request timeout: %1 msec").arg(opts_.checkTimeoutMsec));

            // Запрашиваем статус операции
            statusResponse = opts_.client->getVerificationStatus(ctx, verificationResponse.verificationId);
            if (statusResponse.status == Client::VerificationStatusResponse::Status::IN_PROCESS) {
                // Если операция ещё в процессе, то делаем паузу и повторяем запрос
                QThread::msleep(opts_.checkStatusDelayMsec);
                // Сигнализируем вотчдогу, что запрос ещё жив
                Core::RequestsWatchDog::requestHearthBeat(ctx);
                continue;
            } else
                break;
        }

        // Операция завершилась с каким-то результатом
        bool accepted = statusResponse.status == Client::VerificationStatusResponse::Status::ACCEPTED;
        opts_.auditLog->logAction(ctx, TWOFA_VERIFICATION_REQUEST_DESCR,
            {
                AUDIT_ATTR(OPERATION_ATTR, info.operation),
                AUDIT_ATTR(ADDITIONAL_INFO_ATTR, info.additionalInfo),
                AUDIT_ATTR(RESULT_ATTR, QString(accepted ? "ACCEPTED" : "REJECTED")),
            });
        return accepted;
    } catch (const std::exception& e) {
        auto what = QString::fromUtf8(e.what());
        opts_.auditLog->logAction(ctx, TWOFA_VERIFICATION_REQUEST_DESCR,
            {
                AUDIT_ATTR(OPERATION_ATTR, info.operation),
                AUDIT_ATTR(ADDITIONAL_INFO_ATTR, info.additionalInfo),
                AUDIT_ATTR(ERROR_MESSAGE_ATTR, what),
                AUDIT_ATTR(RESULT_ATTR, QString("FAILED")),
            });
        throw;
    }
}

Id Service::mapUserId(const ContextPtr& ctx, Id localUserId)
{
    auto konturUserId = DB::runWithROTransaction(
        opts_.dbConnection, [&](auto tx) { return opts_.userMappingRepo->findKonturUserId(ctx, tx, localUserId); });
    if (konturUserId)
        return *konturUserId;
    auto userInfo = opts_.client->getUserInfo(ctx, localUserId, opts_.domain);
    if (userInfo.status != Client::UserInfoResponse::Status::PREPARED)
        throw InternalErrorException("<1be7bd8b> User has invalid status is not prepared");
    if (userInfo.userId.isEmpty())
        throw InternalErrorException("<448573bf> Kontur user ID is empty");
    DB::runWithRWTransaction(opts_.dbConnection,
        [&](auto tx) { return opts_.userMappingRepo->saveKonturUserId(ctx, tx, localUserId, userInfo.userId); });
    return userInfo.userId;
}
}
}
