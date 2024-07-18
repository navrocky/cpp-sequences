#pragma once

#include <memory>

namespace HTTP {

class RequestHandler;
using RequestHandlerPtr = std::shared_ptr<RequestHandler>;

class Middleware;
using MiddlewarePtr = std::shared_ptr<Middleware>;

class RequestsWatchDog;
using RequestsWatchDogPtr = std::shared_ptr<RequestsWatchDog>;

}
