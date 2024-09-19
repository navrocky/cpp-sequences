#ifndef HTTP_SERVER_FORWARD_H
#define HTTP_SERVER_FORWARD_H

#include <memory>

class HttpRequest;
using HttpRequestPtr = std::shared_ptr<HttpRequest>;

class HttpResponse;
using HttpResponsePtr = std::shared_ptr<HttpResponse>;

#endif
