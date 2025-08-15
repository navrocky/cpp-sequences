// clazy:excludeall=non-pod-global-static

#include "key_containers_controller.h"

#include <algorithm>

#include <QLoggingCategory>

#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
#include <lib/core/content_type.h>
#include <lib/core/json_tools.h>
#include <lib/core/logger.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/std_tools.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/key_containers.h>
#include <lib/crypto/provider.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/provider.h>

#include "../../http/tools.h"

using namespace std;
using namespace Audit;

namespace ApiV3 {

Q_LOGGING_CATEGORY(log, "ApiV3::KeyContainersController")

AUDIT_DEFINE_ACTION(V3_KEY_CONTAINERS_UPLOAD, "Загрузка ключевого контейнера (API v3)")
AUDIT_DEFINE_ACTION(V3_KEY_CONTAINERS_UPDATE, "Обновление параметров ключевого контейнера (API v3)")
AUDIT_DEFINE_ACTION(V3_KEY_CONTAINERS_REMOVE, "Удаление ключевого контейнера (API v3)")

AUDIT_DEFINE_ATTR(NAME, "Имя контейнера", AttrType::STRING)
AUDIT_DEFINE_ATTR(ALIAS, "Псевдоним контейнера", AttrType::STRING)
AUDIT_DEFINE_ATTR(GROUP, "Группа", AttrType::STRING)
AUDIT_DEFINE_ATTR(METADATA, "Метаданные", AttrType::OBJECT)
AUDIT_DEFINE_ATTR(FILES_COUNT, "Количество файлов", AttrType::INT)
AUDIT_DEFINE_ATTR(TWO_FACTOR_MODE, "Двухфакторное подтверждение", AttrType::STRING)

optional<Crypto::CertInfoFetcher::Info> getCertInfo(
    const ContextPtr& ctx, const Crypto::ProviderNNPtr& cryptoProvider, const QString& certAlias)
{
    try {
        return cryptoProvider->getCertInfoFetcher()->get(ctx, certAlias);
    } catch (const Core::Exception& e) {
        if (e.getUid() == "84a00695") {
            // Не удалось получить контейнер, возможно аппаратный ключ изъят
            return nullopt;
        }
        if (e.getUid() == "dd21c537") {
            // Не удалось открыть контейнер из-за неправильно заданного PIN
            return nullopt;
        }
        if (e.getUid() == "16d3c020") {
            // Требуется PIN код
            return nullopt;
        }
        throw e;
    }
}

struct KeyContainerEx {
    KeyContainers::KeyContainer kc;
    QString onlineStatus;
};

KeyContainerEx kcToKcEx(const KeyContainers::KeyContainer& kc, const std::set<QString>& removableNames)
{
    QString status = "ONLINE";
    if (kc.type == KeyContainers::KeyType::REMOVABLE) {
        if (removableNames.find(kc.name) == removableNames.end()) {
            status = "OFFLINE";
        }
    }
    return KeyContainerEx {
        .kc = kc,
        .onlineStatus = status,
    };
}

KeyContainersController::KeyContainersController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts)
    : ApiController(requestHandler, { .basePath = "/v3" })
    , opts(std::move(opts))
    , uploadRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v3_key_containers_upload", tr("API V3: Number of key containers upload requests")))
{
    addRoute(Method::Post, "/key_containers", { .protectedMethod = true, .heavy = true }, this,
        &KeyContainersController::upload);
    addRoute(Method::Get, "/key_containers", { .protectedMethod = true, .heavy = true }, this,
        &KeyContainersController::list);
    addRoute(Method::Get, "/key_containers/{id}", { .protectedMethod = true, .heavy = true }, this,
        &KeyContainersController::getById);
    addRoute(Method::Patch, "/key_containers/{id}", { .protectedMethod = true, .heavy = true }, this,
        &KeyContainersController::update);
    addRoute(Method::Delete, "/key_containers/{id}", { .protectedMethod = true, .heavy = true }, this,
        &KeyContainersController::remove);
}

HttpPromise KeyContainersController::upload(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        const auto& mime = data->request->mimeType();
        if (Core::ContentType(mime) != Core::ContentType::MULTIPART_FORM_DATA)
            throw Core::IllegalArgumentException("<28c6863c> Unsupported content type");

        auto name = optParameter(data, "name").asString();
        auto alias = optParameter(data, "alias").asString();
        auto group = optParameter(data, "group").asString();
        auto pin = optParameter(data, "pin").asString();
        auto twoFactorMode = optParameter(data, "two_factor_mode").asString();
        auto metaJson = optParameter(data, "metadata").asString();
        QVariant metadata;
        if (metaJson)
            metadata = Core::Json::parseDocument(metaJson->toUtf8()).toVariant();

        auto files = data->request->formFiles() >> mapToVector([](const FormFile& f) {
            return KeyContainers::NewKeyContainerFile {
                .name = f.filename,
                .body = f.file->readAll(),
            };
        });

        auto ctx = getCtx(data);

        auto id = opts.keyContainersService->upload(ctx,
            {
                .name = name,
                .alias = alias,
                .group = group,
                .pin = pin,
                .metadata = metadata,
                .files = files,
                .twoFactorMode
                = twoFactorMode ? std::optional(KeyContainers::twoFactorModeFromStr(*twoFactorMode)) : std::nullopt,
            });

        auto certInfo = getCertInfo(ctx, opts.cryptoProvider, id).value_or(Crypto::CertInfoFetcher::Info());

        opts.auditLog->logAction(ctx, V3_KEY_CONTAINERS_UPLOAD_DESCR,
            {
                AUDIT_ATTR(CommonAttrs::CERT_ID_ATTR, id),
                AUDIT_ATTR(CommonAttrs::CERT_SUBJECT_ATTR, certInfo.subject),
                AUDIT_ATTR(NAME_ATTR, name),
                AUDIT_ATTR(ALIAS_ATTR, alias),
                AUDIT_ATTR(GROUP_ATTR, group),
                AUDIT_ATTR(METADATA_ATTR, metadata),
                AUDIT_ATTR(TWO_FACTOR_MODE_ATTR, twoFactorMode),
                AUDIT_ATTR(FILES_COUNT_ATTR, files.size()),
            });

        QJsonObject o;
        o["id"] = id;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

HttpPromise KeyContainersController::list(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);

        KeyContainers::KeyContainersFilter filter = {};

        auto response = opts.keyContainersService->findAllAndCount(ctx, filter, HTTP::pagingFromGetRequest(data));

        auto kc = opts.cryptoProvider->getRemovableKeyContainers();
        auto removableContainers = kc->getList() >> mapToSet([](const auto& kc) { return kc.name; });

        auto responseEx = PaginatedResult<KeyContainerEx> {
            .total = response.total,
            .items = response.items >> mapToVector([&](const auto& kc) { return kcToKcEx(kc, removableContainers); }),
        };

        data->response->setStatus(HttpStatus::Ok, toJsonDocument(responseEx));
        return data;
    });
}

HttpPromise KeyContainersController::getById(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);

        QString id = requireParameter(data, "id").asString();
        KeyContainers::KeyContainersFilter filter = { .ids = { id } };

        auto kc = opts.keyContainersService->findAll(ctx, filter, { .limit = 1 }) >> firstOrNull();

        if (!kc)
            throw Core::NotFoundException(QString("<30dfe307> Key container not found by id: %1").arg(id));

        auto cryptoKc = opts.cryptoProvider->getRemovableKeyContainers();
        auto removableContainers = cryptoKc->getList() >> mapToSet([](const auto& kc) { return kc.name; });

        data->response->setStatus(HttpStatus::Ok, toJsonDocument(kcToKcEx(*kc, removableContainers)));
        return data;
    });
}

optional<QString> strToOpt(const QString& s) { return s.isEmpty() ? nullopt : optional(s); }

HttpPromise KeyContainersController::update(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        const auto& mime = data->request->mimeType();
        auto ctx = getCtx(data);

        QString id = requireParameter(data, "id").asString();
        OptQString name;
        OptQString alias;
        OptQString group;
        OptQString pin;
        OptQString twoFactorMode;
        QVariant metadata;
        if (Core::ContentType(mime) == Core::ContentType::MULTIPART_FORM_DATA) {
            // TODO: реализовать поддержку optional в параметрах
            name = optParameter(data, "name").asString();
            alias = optParameter(data, "alias").asString();
            group = optParameter(data, "group").asString();
            pin = optParameter(data, "pin").asString();
            twoFactorMode = optParameter(data, "two_factor_mode").asString();
            auto metaJson = optParameter(data, "metadata").asString();
            if (metaJson.has_value())
                metadata = Core::Json::parseDocument(metaJson->toUtf8()).toVariant();
        } else if (Core::ContentType(mime) == Core::ContentType::APPLICATION_JSON) {
            auto json = HTTP::parseJsonBody(data->request);
            Core::QVariantWalker w(json.toVariant());
            name = w["name"].optional<QString>();
            alias = w["alias"].optional<QString>();
            group = w["group"].optional<QString>();
            pin = w["pin"].optional<QString>();
            twoFactorMode = w["two_factor_mode"].optional<QString>();
            metadata = w["metadata"].optional<QVariant>(QVariant());
        } else {
            throw Core::IllegalArgumentException(QString("<40186f9f> Unsupported content type: %1").arg(mime));
        }

        opts.keyContainersService->update(ctx, id,
            {
                .name = name,
                .alias = alias,
                .group = group,
                .pin = pin,
                .metadata = metadata,
                .twoFactorMode
                = twoFactorMode ? std::optional(KeyContainers::twoFactorModeFromStr(*twoFactorMode)) : std::nullopt,
            });

        auto updatedContainer = opts.keyContainersService->findById(ctx, id);
        auto certInfo = getCertInfo(ctx, opts.cryptoProvider, id).value_or(Crypto::CertInfoFetcher::Info());

        opts.auditLog->logAction(ctx, V3_KEY_CONTAINERS_UPDATE_DESCR,
            {
                AUDIT_ATTR(CommonAttrs::CERT_ID_ATTR, id),
                AUDIT_ATTR(CommonAttrs::CERT_NAME_ATTR, updatedContainer->name),
                AUDIT_ATTR(CommonAttrs::CERT_SUBJECT_ATTR, certInfo.subject),
                AUDIT_ATTR(NAME_ATTR, name),
                AUDIT_ATTR(ALIAS_ATTR, alias),
                AUDIT_ATTR(GROUP_ATTR, group),
                AUDIT_ATTR(TWO_FACTOR_MODE_ATTR, twoFactorMode),
                AUDIT_ATTR(METADATA_ATTR, metadata),
            });

        data->response->setStatus(HttpStatus::Ok);
        return data;
    });
}

HttpPromise KeyContainersController::remove(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);
        auto id = requireParameter(data, "id").asString();

        auto container = opts.keyContainersService->findById(ctx, id);
        auto certInfo = getCertInfo(ctx, opts.cryptoProvider, id).value_or(Crypto::CertInfoFetcher::Info());

        opts.keyContainersService->deleteById(ctx, id);

        opts.auditLog->logAction(ctx, V3_KEY_CONTAINERS_REMOVE_DESCR,
            {
                AUDIT_ATTR(CommonAttrs::CERT_ID_ATTR, id),
                AUDIT_ATTR(CommonAttrs::CERT_NAME_ATTR, container->name),
                AUDIT_ATTR(CommonAttrs::CERT_SUBJECT_ATTR, certInfo.subject),
            });

        data->response->setStatus(HttpStatus::Ok);
        return data;
    });
}
}

QJsonValue operator>>(const ApiV3::KeyContainerEx& kc, const ToJsonMarker&)
{
    QJsonObject o;
    o["id"] = kc.kc.id;
    o["type"] = keyTypeToStr(kc.kc.type);
    if (!kc.kc.name.isEmpty())
        o["name"] = kc.kc.name;
    if (!kc.kc.alias.isEmpty())
        o["alias"] = kc.kc.alias;
    if (!kc.kc.group.isEmpty())
        o["group"] = kc.kc.group;
    o["created_at"] = kc.kc.createdAt.toUTC().toString(Qt::DateFormat::ISODate);
    if (kc.kc.updatedAt.isValid())
        o["updated_at"] = kc.kc.updatedAt.toUTC().toString(Qt::DateFormat::ISODate);
    if (!kc.kc.metadata.isNull())
        o["metadata"] = QJsonValue::fromVariant(kc.kc.metadata);
    o["online_status"] = kc.onlineStatus;
    o["two_factor_mode"] = KeyContainers::twoFactorModeToStr(kc.kc.twoFactorMode);
    return o;
}
