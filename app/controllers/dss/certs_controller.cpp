#include "certs_controller.h"

#include <QVariantMap>

#include <lib/cp_dss/certificates_service.h>

#include <http/base_json_serialization.h>
#include <http/tools.h>

namespace DSS {

CertsController::CertsController(
    const HTTP::RequestHandlerPtr& requestHandler, const CpDss::CertificatesServiceNNPtr& certificatesService)
    : ApiController(requestHandler, { .basePath = "/dss/rest/api" })
    , certificatesService(certificatesService)
{
    addRoute(Method::Get, "certificates", { .protectedMethod = true, .heavy = true }, this,
        &CertsController::getCertificates);
}

HttpPromise CertsController::getCertificates(HttpDataPtr data)
{
    auto service = certificatesService;
    return handleAsync([data, service]() {
        auto ctx = HTTP::getCtx(data);

        auto certs = service->getList(ctx);

        // auto keyContainers = keyContainersService->findAll(ctx);
        // auto kcList = QVariantList();
        // for (const auto& kc : keyContainers) {

        //     auto cif = provider->getCertInfoFetcher();
        //     auto certInfo = cif->get(ctx, kc.id);

        //     QVariantMap kcObj;
        //     kcObj["ID"] = kc.name;
        //     kcObj["FriendlyName"] = kc.name;
        //     kcObj["CertificateAuthorityID"] = 7; // TODO: По этому ID можно получить Authority в другом запросе?
        //     kcObj["CertificateBase64"] = certInfo.body.toBase64();
        //     kcObj["CertificateType"] = "ServerSide";
        //     kcObj["CspID"] = "3c4617c7-117b-4a34-b299-2a86bdace6c9"; // TODO: Это идентификатор инсталляции?

        //     kcList.append(kcObj);
        // }

        data->response->setStatus(HttpStatus::Ok, toJsonDocument(certs));
        return data;
    });
}
}
