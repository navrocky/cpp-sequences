#include "key_containers_controller.h"

#include <QLoggingCategory>

#include <lib/core/json_tools.h>
#include <lib/core/std_tools.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/provider.h>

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
}

HttpPromise KeyContainersController::upload(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        const auto& mime = data->request->mimeType();
        if (mime != "multipart/form-data")
            throw Core::IllegalArgumentException("<28c6863c> Unsupported content type");

        auto name = tryGetStrParameter(data, "name");
        auto alias = tryGetStrParameter(data, "alias");
        auto group = tryGetStrParameter(data, "group");
        auto metaJson = tryGetStrParameter(data, "metadata");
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
                .metadata = metadata,
                .files = files,
            });

        QJsonObject o;
        o["id"] = id;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}
}
