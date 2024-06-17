#pragma once

#include <memory>

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class Config;
using ConfigPtr = std::shared_ptr<const Config>;

class X509Certificate;
using X509CertificatePtr = std::shared_ptr<X509Certificate>;

class PrivateKey;
using PrivateKeyPtr = std::shared_ptr<const PrivateKey>;

class X509CertKeyRepository;
using X509CertKeyRepositoryPtr = std::shared_ptr<X509CertKeyRepository>;

}
}
}
