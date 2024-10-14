#include "documents_controller.h"

#include <lib/audit/log.h>
#include <lib/core/base64_tools.h>
#include <lib/core/logger.h>
#include <lib/core/qvariant_walker.h>
#include <lib/cp_dss/documents_service.h>

#include <http/tools.h>

#include "common.h"
#include "serialization.h"

namespace CpDss {

Document::Signature operator>>(const QVariant& v, const ToModelMarker<Document::Signature>&)
{
    Core::QVariantWalker w(v);
    return Document::Signature {
        .type = signatureTypeFromInt(w.walk("Type").required<int>()),
        .certificateId = w.walk("CertificateId").required<IntID>(),
        .pinCode = w.walk("PinCode").optional<QString>(),
        .parameters = w.walk("Parameters").optional<QVariantMap>(),
    };
}

Document operator>>(const QVariant& v, const ToModelMarker<Document>&)
{
    Core::QVariantWalker w(v);
    return Document {
        .content = w.walk("Content").required<QString>().toUtf8() >> Core::Base64::decode(),
        .name = w.walk("Name").optional<QString>(),
        .signature = w.walk("Signature").optional() >> toOptModel<Document::Signature>(),
    };
}

DocumentsController::DocumentsController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts)
    : ApiController(requestHandler, { .basePath = DSS_API_BASE_PATH })
    , opts(std::move(opts))
{
    addRoute(Method::Post, "documents", { .protectedMethod = true, .heavy = true }, this,
        &DocumentsController::postDocuments);
}

HttpPromise DocumentsController::postDocuments(HttpDataPtr data)
{
    auto service = opts.documentsService;
    auto auditLog = opts.auditLog;
    return handleAsync([data, service, auditLog]() {
        auto ctx = HTTP::getCtx(data);
        auto doc = HTTP::parseJsonBody(data->request).toVariant() >> toModel<Document>();
        auto signature = service->processDocument(ctx, doc);

        auditLog->logAction(ctx, "cp_dss_sign_document",
            {
                LOG_VAR(doc.signature->certificateId),
                LOG_VAR(doc.signature->parameters),
            });

        data->response->setStatus(HttpStatus::Ok, toJsonString(QVariant(signature.toBase64())),
            Core::ContentType::APPLICATION_JSON.toString());
        return data;
    });
}

}
