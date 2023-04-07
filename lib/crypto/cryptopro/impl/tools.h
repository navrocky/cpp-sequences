#pragma once

#include <QString>

#include <cpcsp/CSP_WinCrypt.h>

#include <lib/core/exception.h>
#include <lib/core/wrapper.h>

#include "config.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CPCSPException : public Core::Exception {
public:
    CPCSPException(const QString& type, const QString& msg);
};

QString getLastErrorMsg();

QString getContainerName(const QString& keyStore, const QString& certAlias);

Wrapper<HCRYPTPROV> createContext(const ConfigPtr& config, const QString& certAlias);

}
}
}
