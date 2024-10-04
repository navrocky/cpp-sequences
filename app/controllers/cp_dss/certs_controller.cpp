#include "certs_controller.h"

#include <QVariantMap>

#include <lib/core/base64_tools.h>
#include <lib/core/qvariant_walker.h>
#include <lib/cp_dss/certificates_service.h>
#include <lib/cp_dss/documents_service.h>

#include <http/tools.h>

namespace CpDss {

Document::Signature::Type documentSignatureTypeFromString(const QString& s)
{
    if (s == "CAdES")
        return Document::Signature::Type::CAdES;
    else if (s == "CMS")
        return Document::Signature::Type::CMS;
    else if (s == "PDF")
        return Document::Signature::Type::PDF;
    else if (s == "MSOffice")
        return Document::Signature::Type::MSOffice;
    else if (s == "XMLDSig")
        return Document::Signature::Type::XMLDSig;
    else if (s == "GOST3410")
        return Document::Signature::Type::GOST3410;
    else
        throw Core::IllegalArgumentException(QString("<77c75624> Unknown signature type: %1").arg(s));
}

Document::Signature operator>>(const QVariant& v, const ToModelMarker<Document::Signature>&)
{
    Core::QVariantWalker w(v);
    return Document::Signature {
        .type = documentSignatureTypeFromString(w.walk("Type").required<QString>()),
        .certificateId = w.walk("CertificateId").required<IntID>(),
        .pinCode = w.walk("PinCode").required<QString>(),
        .parameters = w.walk("Parameters").required<QVariantMap>(),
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

CertsController::CertsController(const HTTP::RequestHandlerPtr& requestHandler, const Opts& opts)
    : ApiController(requestHandler, { .basePath = "/cp-dss/rest/api" })
    , opts(opts)
{
    addRoute(Method::Get, "certificates", { .protectedMethod = true, .heavy = true }, this,
        &CertsController::getCertificates);
    addRoute(
        Method::Post, "documents", { .protectedMethod = true, .heavy = true }, this, &CertsController::postDocuments);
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

HttpPromise CertsController::postDocuments(HttpDataPtr data)
{
    auto service = opts.documentsService;
    return handleAsync([data, service]() {
        auto ctx = HTTP::getCtx(data);
        auto doc = HTTP::parseJsonBody(data->request).toVariant() >> toModel<Document>();
        auto signature = service->processDocument(ctx, doc);
        data->response->setStatus(
            HttpStatus::Ok, toJsonString(QVariant(signature.toBase64())), Core::ContentType::APPLICATION_JSON.toString());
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
QJsonValue operator>>(const Certificate::SubjectNameComponent& param, const ToJsonMarker& m)
{
    QJsonObject o;
    o["IsRequired"] = param.isRequired;
    o["Name"] = param.name;
    o["Oid"] = param.oid;
    o["Order"] = param.order;
    o["StringIdentifier"] = param.stringIdentifier;
    o["Value"] = param.value;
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
