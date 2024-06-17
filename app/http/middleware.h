#pragma once

#include <lib/3rdparty/http-server/const.h>

namespace HTTP {

class Middleware {
public:
    virtual ~Middleware() { }
    virtual HttpPromise process(HttpDataPtr data) = 0;
};

}
