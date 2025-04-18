#include "cp_dss.h"

#include <algorithm>

#include <QRegularExpression>

#include <lib/core/exception.h>

#include "crypto_context_provider.h"
#include "dss_slave_client.h"
#include "key_containers_enumerator.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {
namespace {
struct ParsedFqcnName {
    QString storage;
    QString keyName;
};

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, fqcnNameRx, ("^\\\\\\\\.\\\\([^\\\\]+)\\\\(.+)$"));

ParsedFqcnName parseFqcnName(const QString& fqcnName)
{
    auto m = fqcnNameRx->match(fqcnName);
    if (!m.hasMatch())
        throw Core::InternalErrorException("<8a09791e>");
    return ParsedFqcnName {
        .storage = m.captured(1),
        .keyName = m.captured(2),
    };
}
}

CpDss::CpDss(Opts&& opts)
    : opts(std::move(opts))
{
}

Promise<QByteArray> CpDss::generateAgreeKey(const ContextPtr& ctx, const QString& keyName, const QByteArray& mask,
    const QByteArray& publicKeyInfo, const QByteArray& ukm)
{
    auto prov = opts.cryptoContextProvider->openByName(ctx, keyName);
    auto targetParsedKey = parseFqcnName(prov.fqcnName);

    // Надо найти все контейнеры хранилища, чтобы по ним было произведено сопоставление хранилища на стороне slave
    auto softwareContainers = KeyContainersEnumerator::enumNames(false);
    auto hardwareContainers = KeyContainersEnumerator::enumNames(true);
    auto containers = softwareContainers;
    containers.insert(containers.end(), hardwareContainers.begin(), hardwareContainers.end());

    QStringList storeKeys;
    for (const QString& key : containers) {
        auto parsedKey = parseFqcnName(key);
        if (targetParsedKey.storage.compare(parsedKey.storage, Qt::CaseInsensitive) == 0)
            storeKeys.push_back(parsedKey.keyName);
    }

    return opts.dssSlaveClient
        ->getAgreeKey(DssSlaveClient::GetAgreeKeyRequest {
            .fqcnKey = prov.fqcnName,
            .storeKeys = storeKeys,
            .publicKey = publicKeyInfo,
            .ukm = ukm,
            .pin = prov.pin,
        })
        .then(
            [](const DssSlaveClient::GetAgreeKeyResponse& response) { return QtPromise::resolve(response.agreeKey); });
}

}
}
}
