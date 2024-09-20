#include "certs_controller.h"

#include <QVariantMap>

#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/provider.h>
#include <lib/key_containers/key_containers.h>

namespace DSS {

CertsController::CertsController(const Crypto::ProviderNNPtr& provider,
    const KeyContainers::KeyContainersServicePtr& keyContainersService, const HTTP::RequestHandlerPtr& requestHandler)
    : ApiController(requestHandler)
    , provider(provider)
    , keyContainersService(keyContainersService)
{
    addRoute(Method::Get, "/dss/rest/api/certificates", { .protectedMethod = true, .heavy = true }, this,
        &CertsController::getCertificates);
}

HttpPromise CertsController::getCertificates(HttpDataPtr data)
{
    return handleAsync([this, data]() {
        auto ctx = getCtx(data);

        auto keyContainers = keyContainersService->findAll(ctx);
        auto kcList = QVariantList();
        for (const auto& kc : keyContainers) {

            auto cif = provider->getCertInfoFetcher();
            auto certInfo = cif->get(ctx, kc.id);

            QVariantMap kcObj;
            kcObj["FriendlyName"] = kc.name;
            kcObj["CertificateAuthorityID"] = 7; // TODO
            kcObj["CertificateBase64"] = certInfo.body.toBase64();

            kcList.append(kcObj);
        }

        data->response->setStatus(HttpStatus::Ok, QJsonDocument::fromVariant(kcList));
        return data;
    });
}
}
