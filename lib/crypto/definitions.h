#pragma once

#include <memory>

#include <QByteArray>

namespace Crypto {

/// @brief Данные (массив байт)
using Data = QByteArray;

class Provider;
using ProviderPtr = std::shared_ptr<const Provider>;

class Digest;
using DigestPtr = std::shared_ptr<const Digest>;

class Signer;
using SignerPtr = std::shared_ptr<const Signer>;

class CMSSigner;
using CMSSignerPtr = std::shared_ptr<const CMSSigner>;

class CertInfoFetcher;
using CertInfoFetcherPtr = std::shared_ptr<const CertInfoFetcher>;

class KeyContainers;
using KeyContainersPtr = std::shared_ptr<const KeyContainers>;

class KeyContainerProvider;
using KeyContainerProviderPtr = std::shared_ptr<const KeyContainerProvider>;

}
