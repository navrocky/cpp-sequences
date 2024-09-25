#pragma once

#include <QByteArray>

#include <lib/core/pointers.h>

namespace Crypto {

/// @brief Данные (массив байт)
using Data = QByteArray;

DEFINE_CLASS_POINTER(Provider)

class Digest;
using DigestPtr = std::shared_ptr<const Digest>;

class Signer;
using SignerPtr = std::shared_ptr<const Signer>;

class CMSSigner;
using CMSSignerPtr = std::shared_ptr<const CMSSigner>;

DEFINE_CLASS_POINTER(CertInfoFetcher);

class KeyContainers;
using KeyContainersPtr = std::shared_ptr<const KeyContainers>;

class KeyContainerProvider;
using KeyContainerProviderPtr = std::shared_ptr<const KeyContainerProvider>;

}
