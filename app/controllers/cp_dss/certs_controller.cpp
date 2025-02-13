#include "certs_controller.h"

#include <QVariantMap>

#include <lib/audit/log.h>
#include <lib/core/base64_tools.h>
#include <lib/core/exception.h>
#include <lib/core/logger.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/unreacheable.h>
#include <lib/cp_dss/certificates_service.h>
#include <lib/cp_dss/documents_service.h>

#include <http/tools.h>

#include "common.h"
#include "serialization.h"

namespace CpDss {

CertsController::CertsController(const HTTP::RequestHandlerPtr& requestHandler, const Opts& opts)
    : ApiController(requestHandler, { .basePath = DSS_API_BASE_PATH })
    , opts(opts)
{
    addRoute(Method::Get, "certificates", { .protectedMethod = true, .heavy = true }, this,
        &CertsController::getCertificates);
    addRoute(Method::Get, "certificates/{id}", { .protectedMethod = true, .heavy = true }, this,
        &CertsController::getCertificate);
    addRoute(Method::Post, "certificates/{id}/pin/validate", { .protectedMethod = true, .heavy = true }, this,
        &CertsController::pinValidate);
}

HttpPromise CertsController::getCertificates(HttpDataPtr data)
{
    auto service = opts.certificatesService;
    return handleAsync([data, service]() {
        auto ctx = HTTP::getCtx(data);
        auto certs = service->getList(ctx);
        data->response->setStatus(HttpStatus::Ok, toJsonDocument(certs));
        return data;
    });
}

HttpPromise CertsController::getCertificate(HttpDataPtr data)
{
    auto service = opts.certificatesService;
    return handleAsync([data, service]() {
        auto ctx = HTTP::getCtx(data);
        auto id = requireParameter(data, "id").asInt();
        auto cert = service->findByDssId(ctx, id);
        if (cert.has_value())
            data->response->setStatus(HttpStatus::Ok, toJsonDocument(*cert));
        else
            data->response->setStatus(HttpStatus::NotFound);
        return data;
    });
}

HttpPromise CertsController::pinValidate(HttpDataPtr data)
{
    auto service = opts.certificatesService;
    return handleAsync([data, service]() {
        auto ctx = HTTP::getCtx(data);
        auto id = requireParameter(data, "id").asInt();
        auto result = service->pinValidate(ctx, id);
        QJsonObject o;
        o["ErrorDescription"] = result.errorDescription ? *result.errorDescription : QJsonValue();
        o["IsValid"] = result.isValid;
        o["Remaining"] = result.remaining;
        data->response->setStatus(HttpStatus::Ok, QJsonDocument(o));
        return data;
    });
}

QJsonValue operator>>(const Certificate::Status::StatusEnum& v, const ToJsonMarker& m)
{
    switch (v) {
        case Certificate::Status::StatusEnum::Null:
            return "NULL";
        case Certificate::Status::StatusEnum::Active:
            return "ACTIVE";
        case Certificate::Status::StatusEnum::Hold:
            return "HOLD";
        case Certificate::Status::StatusEnum::NotValid:
            return "NOT_VALID";
        case Certificate::Status::StatusEnum::OutOfOrder:
            return "OUT_OF_ORDER";
        case Certificate::Status::StatusEnum::Revoked:
            return "REVOKED";
    }
    std::unreachable();
}

QJsonValue operator>>(const Certificate::Status::RevokationInfo& v, const ToJsonMarker& m)
{
    QJsonObject o;
    // TODO
    return o;
}

QJsonValue operator>>(const Certificate::Status& cert, const ToJsonMarker& m)
{
    QJsonObject o;
    o["ActiveCertId"] = cert.activeCertId;
    o["PinCode"] = cert.pinCode >> toJson();
    o["RevocationInfo"] = cert.revocationInfo >> toJson();
    o["Value"] = cert.value >> toJson();
    return o;
}

QJsonValue operator>>(const Certificate::Type& v, const ToJsonMarker& m)
{
    switch (v) {
        case Certificate::Type::ServerSide:
            return "ServerSide";
        case Certificate::Type::ClientSide:
            return "ClientSide";
    }
    std::unreachable();
}

QJsonValue operator>>(const Certificate::KeyStorageType& v, const ToJsonMarker& m)
{
    switch (v) {
        case Certificate::KeyStorageType::Server:
            return "Server";
        case Certificate::KeyStorageType::Mobile:
            return "Mobile";
        case Certificate::KeyStorageType::UserKeyCarrier:
            return "UserKeyCarrier";
    }
    std::unreachable();
}

QJsonValue operator>>(const Certificate::ServerKeyStorageInfo& info, const ToJsonMarker& m)
{
    QJsonObject o;
    o["StorageType"] = info.storageType >> toJson();
    return o;
}

QJsonValue operator>>(const Certificate::UserKeyCarrierKeyStorageInfo& info, const ToJsonMarker& m)
{
    throw Core::TODOException("<d487f6f5>");
}

QJsonValue operator>>(const Certificate::MobileKeyStorageInfo& info, const ToJsonMarker& m)
{
    throw Core::TODOException("<3ddf0a01>");
}

QJsonValue operator>>(const Certificate& cert, const ToJsonMarker& m)
{
    QJsonObject o;
    o["ID"] = cert.id;
    o["FriendlyName"] = cert.friendlyName;
    o["CertificateAuthorityID"] = cert.certificateAuthorityID;
    o["CertificateBase64"] = cert.certificateBase64;
    o["CertificateType"] = cert.certificateType >> toJson();
    o["CspID"] = cert.cspID;
    o["HasPin"] = cert.hasPin;
    o["HashAlgorithms"] = cert.hashAlgorithms >> toJson();
    o["IsArchived"] = cert.isArchived;
    o["IsDefault"] = cert.isDefault;
    o["IssuerName"] = cert.issuerName >> toJson();
    o["PrivateKeyNotAfter"] = cert.privateKeyNotAfter >> toJson();
    o["PrivateKeyNotBefore"] = cert.privateKeyNotBefore >> toJson();
    o["ProviderName"] = cert.providerName >> toJson();
    o["ProviderType"] = cert.providerType;
    o["RemainingPinAttempts"] = cert.remainingPinAttempts;
    o["SerialNumber"] = cert.serialNumber;
    o["Status"] = cert.status >> toJson();
    o["Storage"] = cert.storage >> toJson();
    o["StorageInfo"] = cert.storageInfo >> toJson();
    o["SubjectName"] = cert.subjectName >> toJson();
    o["Thumbprint"] = cert.thumbprint;
    o["UserId"] = cert.userId;
    o["ValidFrom"] = cert.validFrom;
    o["ValidTo"] = cert.validTo;
    return o;
}

}
