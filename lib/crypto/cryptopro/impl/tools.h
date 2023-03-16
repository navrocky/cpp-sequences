#pragma once

#include <QString>

#include <lib/core/exception.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CPCSPException : public Core::Exception {
public:
    CPCSPException(const QString& msg);
};

QString getLastErrorMsg();

}
}
}

