#pragma once

#include "../../cp_dss.h"

#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CpDss : public Crypto::CpDss {
public:
    struct Opts {
        CryptoContextProviderNNPtr cryptoContextProvider;
        DssSlaveClientNNPtr dssSlaveClient;
    };

    CpDss(Opts&& opts);
    Promise<QByteArray> generateAgreeKey(const ContextPtr& ctx, const QString& keyName, const QByteArray& mask,
        const QByteArray& publicKeyInfo, const QByteArray& ukm) override;

private:
    Opts opts;
};

}
}
}
