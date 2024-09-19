#include "mocked_http_server.h"

#include <QRegularExpression>

#include <lib/core/exception.h>

MockedHttpServer::MockedHttpServer(MockedHttpServerConfig config)
    : config(config)
    , httpServer(([&]() {
        HttpServerConfig c;
        c.port = config.port;
        return c;
    })(),
          this)
{
}

void MockedHttpServer::mock(const RequestMatcher& matcher, const RequestHandler& handler)
{
    handlers.push_back({ .matcher = matcher, .handler = handler });
}

void MockedHttpServer::listen()
{
    if (!httpServer.listen())
        throw Core::InternalErrorException(QString("<bc06aa97> Cannot start server on port: %1").arg(config.port));
}

HttpPromise MockedHttpServer::handle(HttpDataPtr data)
{
    for (const auto& h : handlers) {
        if (h.matcher(data)) {
            return h.handler(data);
        }
    }
    data->response->setError(
        HttpStatus::NotFound, QString("<eea88108> Handler not found for: %1").arg(data->request->uriStr()));

    return HttpPromise::resolve(data);
}

MockedHttpServer::RequestMatcher matchRequestRx(const QString& method, const QString& rx)
{
    QRegularExpression regExp(rx);
    return [method, regExp](HttpDataPtr data) {
        if (data->request->method().toLower() != method.toLower())
            return false;
        auto m = regExp.match(data->request->uriStr());
        return m.hasMatch();
    };
}
