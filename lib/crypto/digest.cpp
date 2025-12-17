// clazy:excludeall=non-pod-global-static

#include "digest.h"

#include <map>

#include <QStringList>

#include <lib/core/exception.h>
#include <lib/core/unreacheable.h>

namespace Crypto {

static const std::map<QString, Digest::Algorithm> algMapping = {
    { "GOST_3411_2012_256", Digest::Algorithm::GOST_3411_2012_256 },
    { "GOST_3411_2012_512", Digest::Algorithm::GOST_3411_2012_512 },
    { "SHA1", Digest::Algorithm::SHA1 },
};

Digest::Algorithm Digest::stringToAlgorithm(const QString& s)
{
    auto it = algMapping.find(s);
    if (it != algMapping.end())
        return it->second;

    QStringList sl;
    for (const auto& p : algMapping) {
        sl << p.first;
    }

    throw Core::Exception(Core::StdError::IllegalArgument,
        QString("<c5cb61e4> Unsupported algorithm: %1. Valid is: %2").arg(s, sl.join(", ")));
}

QString Digest::algorithmToString(Algorithm alg)
{
    switch (alg) {
        case Crypto::Digest::Algorithm::GOST_3411_2012_256:
            return "GOST_3411_2012_256";
        case Crypto::Digest::Algorithm::GOST_3411_2012_512:
            return "GOST_3411_2012_512";
        case Crypto::Digest::Algorithm::SHA1:
            return "SHA1";
    }
    std::unreachable();
}
}
