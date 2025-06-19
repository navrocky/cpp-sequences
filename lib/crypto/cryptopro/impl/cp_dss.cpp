#include "cp_dss.h"

#include <algorithm>

#include <lib/core/exception.h>
#include <lib/core/logger.h>
#include <lib/core/std_tools.h>

#include "crypto_context_provider.h"
#include "dss_slave_client.h"
#include "key_containers_enumerator.h"
#include "removable_key_containers.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {
namespace {
CLASS_LOGGER(Crypto::CryptoPro::Impl)
}

CpDss::CpDss(Opts&& opts)
    : opts(std::move(opts))
{
}

Promise<QByteArray> CpDss::generateAgreeKey(const ContextPtr& ctx, const QString& keyName, const QByteArray& mask,
    const QByteArray& publicKeyInfo, const QByteArray& ukm)
{
    auto prov = opts.cryptoContextProvider->openByName(ctx, keyName);
    auto rkc = static_cast<Crypto::CryptoPro::Impl::RemovableKeyContainers*>(opts.removableKeyContainers.get());
    auto originalName = rkc->findOriginalNameByNormalized(prov.fqcnName);
    auto targetParsedKey = parseFqcnName(originalName.isEmpty() ? prov.fqcnName : originalName);

    // Надо найти все контейнеры хранилища, чтобы по ним было произведено сопоставление хранилища на стороне slave
    auto containers = KeyContainersEnumerator::enumNames({
        KeyContainersEnumerator::KeyType::Hardware,
        KeyContainersEnumerator::KeyType::Cloud,
        KeyContainersEnumerator::KeyType::HDImage,
    });

    QStringList storeKeys;
    for (const QString& key : containers) {
        auto parsedKey = parseFqcnName(key);
        if (targetParsedKey.storage.compare(parsedKey.storage, Qt::CaseInsensitive) == 0)
            storeKeys.push_back(parsedKey.keyName);
    }

    return opts.dssSlaveClient
        ->getAgreeKey(ctx,
            DssSlaveClient::GetAgreeKeyRequest {
                .fqcnKey = prov.fqcnName,
                .storeKeys = storeKeys,
                .publicKey = publicKeyInfo,
                .ukm = ukm,
                .mask = mask,
                .pin = prov.pin,
            })
        .then(
            [](const DssSlaveClient::GetAgreeKeyResponse& response) { return QtPromise::resolve(response.agreeKey); });
}

}
}
}
