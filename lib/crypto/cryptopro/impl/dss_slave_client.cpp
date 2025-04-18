#include "dss_slave_client.h"

#include <QCryptographicHash>
#include <QUrlQuery>

#include <lib/core/base64_tools.h>
#include <lib/core/http_client_tools.h>
#include <lib/core/qvariant_walker.h>

using namespace Core;

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {
QByteArray calcKeysHash(QStringList keys)
{
    auto sortedKeys = keys;
    std::sort(sortedKeys.begin(), sortedKeys.end());
    auto joinedKeys = sortedKeys.join(",").toUtf8();
    return QCryptographicHash::hash(joinedKeys, QCryptographicHash::Md5);
}

QByteArray escapeBase64QueryParameter(const QByteArray& ba)
{
    auto res = QString::fromUtf8(ba);
    res.replace("+", "%2B");
    return res.toUtf8();
}

}

DssSlaveClient::DssSlaveClient(Opts&& opts)
    : opts(std::move(opts))
{
}

Promise<DssSlaveClient::GetAgreeKeyResponse> DssSlaveClient::getAgreeKey(const GetAgreeKeyRequest& request)
{
    if (opts.baseUrl.isEmpty())
        throw Core::InternalErrorException("<c2ac54fd> DSS slave base url not defined");
    auto url = QUrl(opts.baseUrl).resolved(QUrl("/agree-key"));
    auto keysHash = calcKeysHash(request.storeKeys).toBase64();
    QUrlQuery q;
    q.addQueryItem("key", request.fqcnKey);
    q.addQueryItem("store-keys-hash", escapeBase64QueryParameter(keysHash));
    q.addQueryItem("public-key", escapeBase64QueryParameter(request.publicKey.toBase64()));
    q.addQueryItem("pin", request.pin);
    q.addQueryItem("ukm", escapeBase64QueryParameter(request.ukm.toBase64()));
    url.setQuery(q);
    QNetworkRequest req(url);
    return promisify(opts.networkAccessManager->get(req)).then([](ReplyPtr reply) {
        auto agreeKey = reply->readAll() >> Base64::decode();
        return GetAgreeKeyResponse {
            .agreeKey = agreeKey,
        };
    });
}

}
}
}
