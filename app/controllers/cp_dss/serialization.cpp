// clazy:excludeall=non-pod-global-static

#include "serialization.h"

#include <QGlobalStatic>

#include <lib/core/exception.h>

namespace CpDss {

const static std::map<SignatureType, QString> SIGNATURE_TYPES {
    { SignatureType::CAdES, "CAdES" },
    { SignatureType::CMS, "CMS" },
    { SignatureType::PDF, "PDF" },
    { SignatureType::MSOffice, "MSOffice" },
    { SignatureType::XMLDSig, "XMLDSig" },
    { SignatureType::GOST3410, "GOST3410" },
};

SignatureType signatureTypeFromString(const QString& s)
{
    for (const auto& p : SIGNATURE_TYPES) {
        if (p.second == s)
            return p.first;
    }
    throw Core::IllegalArgumentException(QString("<77c75624> Unknown signature type: %1").arg(s));
}

SignatureType signatureTypeFromInt(int i)
{
    for (const auto& p : SIGNATURE_TYPES) {
        if (static_cast<int>(p.first) == i)
            return p.first;
    }
    throw Core::IllegalArgumentException(QString("<48af3e08> Unknown signature type: %1").arg(i));
}

QJsonValue operator>>(const SignatureType& p, const ToJsonMarker&)
{
    auto it = SIGNATURE_TYPES.find(p);
    if (it == SIGNATURE_TYPES.end())
        throw Core::IllegalArgumentException("<6b120b15>");
    return it->second;
}

QJsonValue operator>>(const SubjectNameComponent& param, const ToJsonMarker& m)
{
    QJsonObject o;
    o["IsRequired"] = param.isRequired;
    o["Name"] = param.name;
    o["Oid"] = param.oid;
    o["Order"] = param.order;
    o["StringIdentifier"] = param.stringIdentifier >> toJson();
    o["Value"] = param.value >> toJson();
    return o;
}
}
