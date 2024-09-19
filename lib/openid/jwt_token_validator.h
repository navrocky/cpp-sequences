#pragma once

#include <lib/core/promise.h>
#include <lib/core/context.h>
#include <lib/core/result.h>
#include <lib/crypto/definitions.h>

#include "definitions.h"

template <typename T>
class Require : public T {
public:
    Require(const T& v) { *this = v; }
};

namespace OpenId {

class JwtTokenValidator {
public:
    struct Opts {
        ConfigurationServicePtr configurationService;
        Crypto::ProviderPtr cryptoProvider;
    };

    JwtTokenValidator(const Opts& opts);

    Promise<Result<>> validate(const ContextPtr& ctx, const JwtTokenPtr& token);

private:
    Opts opts;
};

}
