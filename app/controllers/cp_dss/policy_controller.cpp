#include "policy_controller.h"

#include <lib/core/unreacheable.h>
#include <lib/cp_dss/policy_service.h>

#include <http/tools.h>

#include "serialization.h"
#include "common.h"

namespace CpDss {

PolicyController::PolicyController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts)
    : ApiController(requestHandler, { .basePath = DSS_API_BASE_PATH })
    , opts(opts)
{
    addRoute(Method::Get, "policy", { .protectedMethod = true, .heavy = true }, this, &PolicyController::getPolicy);
}

HttpPromise PolicyController::getPolicy(HttpDataPtr data)
{
    auto service = opts.policyService;
    bool sslEnabled = opts.sslEnabled;
    return handleAsync([data, service, sslEnabled]() {
        auto ctx = HTTP::getCtx(data);

        auto response = HTTP::readFile(":/mocks/policy_response.json");
        data->response->setStatus(HttpStatus::Ok, response, "application/json; charset=utf-8");

        // auto requestHost = HTTP::getRequestHost(*data->request, sslEnabled);
        // auto policy = service->getPolicy(ctx, requestHost);
        // data->response->setStatus(HttpStatus::Ok, toJsonDocument(policy));
        return data;
    });
}

QJsonValue operator>>(const Policy::ActionPolicy::Action& p, const ToJsonMarker&)
{
    switch (p) {
        case Policy::ActionPolicy::Action::Issue:
            return "Issue";
        case Policy::ActionPolicy::Action::SignDocument:
            return "SignDocument";
        case Policy::ActionPolicy::Action::SignDocuments:
            return "SignDocuments";
        case Policy::ActionPolicy::Action::DecryptDocument:
            return "DecryptDocument";
        case Policy::ActionPolicy::Action::CreateRequest:
            return "CreateRequest";
        case Policy::ActionPolicy::Action::ChangePin:
            return "ChangePin";
        case Policy::ActionPolicy::Action::RenewCertificate:
            return "RenewCertificate";
        case Policy::ActionPolicy::Action::RevokeCertificate:
            return "RevokeCertificate";
        case Policy::ActionPolicy::Action::HoldCertificate:
            return "HoldCertificate";
        case Policy::ActionPolicy::Action::UnholdCertificate:
            return "UnholdCertificate";
        case Policy::ActionPolicy::Action::DeleteCertificate:
            return "DeleteCertificate";
        case Policy::ActionPolicy::Action::PrivateKeyAccess:
            return "PrivateKeyAccess";
    }
    std::unreachable();
}

QJsonValue operator>>(const Policy::DSSCAType& p, const ToJsonMarker&)
{
    switch (p) {
        case Policy::DSSCAType::CryptoProCA15Enroll:
            return "CryptoProCA15Enroll";
        case Policy::DSSCAType::CryptoProCA20Enroll:
            return "CryptoProCA20Enroll";
        case Policy::DSSCAType::DSSOutOfBandEnroll:
            return "DSSOutOfBandEnroll";
    };
    std::unreachable();
}

QJsonValue operator>>(const Policy::X509RevocationFlag& p, const ToJsonMarker&)
{
    switch (p) {
        case Policy::X509RevocationFlag::ExcludeRoot:
            return "ExcludeRoot";
    };
    std::unreachable();
}

QJsonValue operator>>(const Policy::CertificateValidationMode& p, const ToJsonMarker&)
{
    switch (p) {
        case Policy::CertificateValidationMode::CertificateAuthority:
            return "CertificateAuthority";
        case Policy::CertificateValidationMode::ChainOnline:
            return "ChainOnline";
        case Policy::CertificateValidationMode::ChainOffline:
            return "ChainOffline";
        case Policy::CertificateValidationMode::NoCheck:
            return "NoCheck";
        case Policy::CertificateValidationMode::OCSP:
            return "OCSP";
    }
    std::unreachable();
}

QJsonValue operator>>(const Policy::CaPolicy& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["Active"] = p.active >> toJson();
    o["AllowUserMode"] = p.allowUserMode >> toJson();
    o["CAType"] = p.caType >> toJson();
    o["CryptoProviderInfos"] = p.cryptoProviderInfos >> toJson();
    o["EKUTemplates"] = p.ekuTemplates >> toJson();
    o["ExtensionsPolicy"] = p.extensionsPolicy >> toJson();
    o["ID"] = p.id >> toJson();
    o["Name"] = p.name >> toJson();
    o["NamePolicy"] = p.namePolicy >> toJson();
    o["RevocationFlag"] = p.revocationFlag >> toJson();
    o["SNChangesEnable"] = p.snChangesEnable >> toJson();
    o["ShowInUi"] = p.showInUi >> toJson();
    o["ValidationMode"] = p.validationMode >> toJson();
    return o;
}

QJsonValue operator>>(const Policy::ActionPolicy& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["Action"] = p.action >> toJson();
    o["DisplayName"] = p.displayName >> toJson();
    o["MfaRequired"] = p.mfaRequired >> toJson();
    o["Uri"] = p.uri >> toJson();
    return o;
}

QJsonValue operator>>(const Policy::PinCodeMode& p, const ToJsonMarker&)
{
    switch (p) {
        case Policy::PinCodeMode::Allow:
            return "Allow";
        case Policy::PinCodeMode::Required:
            return "Required";
        case Policy::PinCodeMode::Forbid:
            return "Forbid";
    }
    std::unreachable();
}

QJsonValue operator>>(const Policy::TransactionConfirmation& p, const ToJsonMarker&)
{
    switch (p) {
        case Policy::TransactionConfirmation::NotSet:
            return "NotSet";
    };
    std::unreachable();
}

QJsonValue operator>>(const Policy::CertExtensionData& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["Oid"] = p.oid >> toJson();
    o["Value"] = QString(p.value.toBase64()) >> toJson();
    o["Critical"] = p.critical >> toJson();
    return o;
}

QJsonValue operator>>(const Policy::CSPsPolicy& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["ID"] = p.id >> toJson();
    o["GroupID"] = p.groupID >> toJson();
    o["TypeID"] = p.typeID >> toJson();
    o["ProviderName"] = p.providerName >> toJson();
    o["ProviderType"] = p.providerType >> toJson();
    o["KeyLength"] = p.keyLength >> toJson();
    o["HashAlgorithms"] = p.hashAlgorithms >> toJson();
    o["Description"] = p.description >> toJson();
    o["SupportedParamSets"] = p.supportedParamSets >> toJson();
    return o;
}

QJsonValue operator>>(const Policy::ProcessingTemplateInfo& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["ID"] = p.id >> toJson();
    o["Description"] = p.description >> toJson();
    o["ProcessingRulesIds"] = p.processingRulesIds >> toJson();
    return o;
}

QJsonValue operator>>(const Policy::TspService& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["Name"] = p.name >> toJson();
    o["Title"] = p.title >> toJson();
    o["Url"] = p.url >> toJson();
    return o;
}

QJsonValue operator>>(const Policy::DssCryptoProviderInfo& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["ProvType"] = p.provType >> toJson();
    o["Priority"] = p.priority >> toJson();
    return o;
}

QJsonValue operator>>(const Policy& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["ActionPolicy"] = p.actionPolicy >> toJson();
    o["AllowHashSigning"] = p.allowHashSigning >> toJson();
    o["AllowThirdPartyTsp"] = p.allowThirdPartyTsp >> toJson();
    o["AllowedSignatureTypes"] = p.allowedSignatureTypes >> toJson();
    o["CAPolicy"] = p.caPolicy >> toJson();
    o["CSPsPolicy"] = p.cspsPolicy >> toJson();
    o["PinCodeMode"] = p.pinCodeMode >> toJson();
    o["ProcessingTemplates"] = p.processingTemplates >> toJson();
    o["TransactionConfirmation"] = p.transactionConfirmation >> toJson();
    o["TspServices"] = p.tspServices >> toJson();
    return o;
}

}
