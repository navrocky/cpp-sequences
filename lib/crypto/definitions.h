#pragma once

#include <QByteArray>

#include <lib/core/pointers.h>

namespace Crypto {

/// Данные (массив байт)
using Data = QByteArray;

DEFINE_CLASS_POINTER(Provider)
DEFINE_CLASS_POINTER(Digest)
DEFINE_CLASS_POINTER(Signer)
DEFINE_CLASS_POINTER(CMSSigner)
DEFINE_CLASS_POINTER(CertInfoFetcher)
DEFINE_CLASS_POINTER(KeyContainers)
DEFINE_CLASS_POINTER(KeyContainerProvider)
DEFINE_CLASS_POINTER(RemovableKeyContainers)
#ifdef USE_CRYPTOPRO_DSS
DEFINE_CLASS_POINTER(CpDss)
#endif

}
