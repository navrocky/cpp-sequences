#include "key_containers_controller.h"

#include <QLoggingCategory>

#include <lib/core/json_tools.h>
#include <lib/core/std_tools.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/provider.h>

#include "../../http/base_json_serialization.h"
#include "../../http/tools.h"

namespace ApiV3 {

Q_LOGGING_CATEGORY(log, "ApiV3::KeyContainersController")

KeyContainersController::KeyContainersController(const HTTP::RequestHandlerPtr& requestHandler,
    const KeyContainers::KeyContainersServicePtr& keyContainersService, QObject* parent)
    : ApiController(requestHandler, parent)
    , keyContainersService(keyContainersService)
    , uploadRequests(Telemetry::Metrics::Provider::instance()->createUIntCounter(
          "api_v1_raw_sign_requests", tr("API V3: Number of key containers upload requests")))
{
    addRoute(Method::Post, "^/v3/key_containers$", { .protectedMethod = true, .heavy = true }, this,
        &KeyContainersController::upload);
    addRoute(Method::Get, "^/v3/key_containers$", { .protectedMethod = true, .heavy = true }, this,
        &KeyContainersController::list);
    addRoute(Method::Delete, "^/v3/key_containers/(?<id>\\w+)$", { .protectedMethod = true, .heavy = true }, this,
        &KeyContainersController::remove);
}

HttpPromise KeyContainersController::upload(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        const auto& mime = data->request->mimeType();
        if (mime != "multipart/form-data")
            throw Core::IllegalArgumentException("<28c6863c> Unsupported content type");

        auto name = optParameter(data, "name").asString();
        auto alias = optParameter(data, "alias").asString();
        auto group = optParameter(data, "group").asString();
        auto pin = optParameter(data, "pin").asString();
        auto metaJson = optParameter(data, "metadata").asString();
        QVariant metadata;
        if (!metaJson.isEmpty())
            metadata = Core::Json::parseDocument(metaJson.toUtf8()).toVariant();

        auto files = data->request->formFiles() >> mapToVector([](const FormFile& f) {
            return KeyContainers::NewKeyContainerFile {
                .name = f.filename,
                .body = f.file->readAll(),
            };
        });

        auto ctx = getCtx(data);

        auto id = keyContainersService->upload(ctx,
            {
                .name = name,
                .alias = alias,
                .group = group,
                .pin = pin,
                .metadata = metadata,
                .files = files,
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

        auto response = keyContainersService->findAllAndCount(ctx, filter, HTTP::pagingFromGetRequest(data));

        data->response->setStatus(HttpStatus::Ok, toJsonDocument(response));
        return data;
    });
}

HttpPromise KeyContainersController::remove(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);
        auto id = requireParameter(data, "id").asString();
        keyContainersService->deleteById(ctx, id);
        data->response->setStatus(HttpStatus::Ok);
        return data;
    });
}
}

template <>
QJsonValue toJson(const KeyContainers::KeyContainer& kc)
{
    QJsonObject o;
    o["id"] = kc.id;
    if (!kc.name.isEmpty())
        o["name"] = kc.name;
    if (!kc.alias.isEmpty())
        o["alias"] = kc.alias;
    if (!kc.group.isEmpty())
        o["group"] = kc.group;
    o["created_at"] = kc.createdAt.toUTC().toString(Qt::DateFormat::ISODate);
    if (!kc.metadata.isNull())
        o["metadata"] = QJsonValue::fromVariant(kc.metadata);
    return o;
}
