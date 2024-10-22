#pragma once

#include <lib/core/json_tools.h>
#include <lib/cp_dss/model.h>

namespace CpDss {

SignatureType signatureTypeFromString(const QString& s);
SignatureType signatureTypeFromInt(int i);

QJsonValue operator>>(const SignatureType& p, const ToJsonMarker&);
QJsonValue operator>>(const SubjectNameComponent& param, const ToJsonMarker& m);

}
