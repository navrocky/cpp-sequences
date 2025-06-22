#include "keys_controller.h"

#include <lib/audit/log.h>
#include <lib/core/base64_tools.h>
#include <lib/core/qvariant_walker.h>
#include <lib/cp_dss/keys_service.h>

#include <http/tools.h>

#include "common.h"

using namespace Audit;

namespace CpDss {

AUDIT_DEFINE_ACTION(CP_DSS_KEY_AGREE, "Выработка ключа согласования (КриптоПро DSS v1)")
AUDIT_DEFINE_ATTR(DSS_CERTIFICATE_ID, "DSS идентификатор сертификата", AttrType::INT)
AUDIT_DEFINE_ATTR(SIGNATURE_PARAMS, "Параметры подписи", AttrType::OBJECT)

KeysController::KeysController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts)
    : ApiController(requestHandler, { .basePath = DSS_API_BASE_PATH })
    , opts(std::move(opts))
{
    addRoute(Method::Get, "keys/{id}/params", { .protectedMethod = true, .heavy = true }, this,
        &KeysController::getKeyParams);
    addRoute(Method::Post, "keys/agree", { .protectedMethod = true, .heavy = true }, this, &KeysController::keyAgree);
}

HttpPromise KeysController::getKeyParams(HttpDataPtr data)
{
    auto ctx = HTTP::getCtx(data);

    auto param = requireParameter(data, "param").asString();

    QString result;

    // TODO
    if (param == "container_extensions")
        result = "null";
    else if (param == "key_permissions")
        result = "null";
    else if (param == "KeySpec")
        result = "\"1\"";
    else
        throw Core::IllegalArgumentException(QString("<813afae7> Unsupported param: %1").arg(param));

    data->response->setStatus(HttpStatus::Ok, result, Core::ContentType::APPLICATION_JSON_UTF8);
    return QtPromise::resolve(data);
}

HttpPromise KeysController::keyAgree(HttpDataPtr data)
{
    const auto& mime = data->request->mimeType();
    if (Core::ContentType(mime) != Core::ContentType::APPLICATION_JSON)
        throw Core::IllegalArgumentException(QString("<baaeac92> Unsupported content type: %1").arg(mime));
    auto ctx = getCtx(data);
    auto json = HTTP::parseJsonBody(data->request);
    Core::QVariantWalker w(json.toVariant());
    auto certId = w["CertificateId"].required<IntID>();
    auto mask = w["Mask"].required<QString>().toUtf8() >> Core::Base64::decode();
    auto publicKeyInfo = w["PublicKeyInfo"].required<QString>().toUtf8() >> Core::Base64::decode();
    auto ukm = w["Ukm"].required<QString>().toUtf8() >> Core::Base64::decode();

    opts.auditLog->logAction(ctx, CP_DSS_KEY_AGREE_DESCR,
        {
            AUDIT_ATTR(DSS_CERTIFICATE_ID_ATTR, certId),
        });

    return opts.keysService->getAgreeKey(ctx, certId, mask, publicKeyInfo, ukm)
        .then([data](const QByteArray& agreeKey) {
            data->response->setStatus(HttpStatus::Ok,
                QString("\"%1\"").arg(agreeKey >> Core::Base64::encodeToString()).toUtf8(),
                Core::ContentType::APPLICATION_JSON_UTF8);
            return data;
        });
}
}
