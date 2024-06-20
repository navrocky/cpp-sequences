#pragma once

#include <QString>

#include <cpcsp/CSP_WinCrypt.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/core/exception.h>
#include <lib/core/wrapper.h>

#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

// By now provType seems to be ignored by CryptoPro, so for example we can open a container with GOST_2012_256 keys
// by PROV_RSA_AES provider
static const auto DefaultProvType = PROV_GOST_2012_256;
static const auto Encoding = PKCS_7_ASN_ENCODING | X509_ASN_ENCODING;

class CPCSPException : public Core::Exception {
public:
    CPCSPException(const QString& type, const QString& msg);
    CPCSPException(const QString& msg);
};

struct ProviderInfo {
    HCRYPTPROV hProv;
    DWORD keySpec;
};

Wrapper<ProviderInfo> createEmptyProvider();
Wrapper<ProviderInfo> createProvider(const ConfigPtr& config, const QString& certAlias);
Wrapper<PCCERT_CONTEXT> loadCertFromStore(const ConfigPtr& config, const QString& certAlias);

}
}
}
