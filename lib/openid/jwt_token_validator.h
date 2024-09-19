#pragma once

#include <mutex>
#include <optional>

#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>
#include <lib/core/context.h>
#include <lib/core/result.h>
#include <lib/crypto/definitions.h>

#include "client.h"
#include "jwt_token.h"

template <typename T>
class Require : public T {
public:
    Require(const T& v) { *this = v; }
};

namespace OpenId {

class JwtTokenValidator {
public:
    struct Opts {
        ClientPtr client;
        Crypto::ProviderPtr cryptoProvider;
    };

    JwtTokenValidator(const Opts& opts);

    using ValidationResult = std::variant<>;

    QtPromise::QPromise<Result<>> validate(const ContextPtr& ctx, const JwtTokenPtr& token);

private:
    Result<> validateImpl(const ContextPtr& ctx, const Keys& keys, const JwtTokenPtr& token);

    Opts opts;
    std::mutex keysMutex;
    std::optional<Keys> keys;
};

}
