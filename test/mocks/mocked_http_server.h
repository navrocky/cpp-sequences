#pragma once

#include <functional>

#include <lib/3rdparty/http-server/httpServer.h>

struct MockedHttpServerConfig {
    int port = 8080;
};

class MockedHttpServer : private HttpRequestHandler {
public:
    using RequestMatcher = std::function<bool(HttpDataPtr data)>;
    using RequestHandler = std::function<HttpPromise(HttpDataPtr data)>;

    MockedHttpServer(MockedHttpServerConfig config = MockedHttpServerConfig());

    void mock(const RequestMatcher& matcher, const RequestHandler& handler);

    void listen();

    const MockedHttpServerConfig& getConfig() const { return config; }

private:
    struct RequestHandlerRec {
        RequestMatcher matcher;
        RequestHandler handler;
    };

    HttpPromise handle(HttpDataPtr data) override;

    MockedHttpServerConfig config;
    HttpServer httpServer;
    std::vector<RequestHandlerRec> handlers;
};

MockedHttpServer::RequestMatcher matchRequestRx(const QString& method, const QString& rx);
