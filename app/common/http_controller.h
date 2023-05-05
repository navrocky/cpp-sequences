#pragma once

#include <QObject>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpRequestHandler.h>
#include <lib/3rdparty/http-server/httpRequestRouter.h>
#pragma GCC diagnostic pop

#include "definitions.h"

class HttpController : public QObject {
    Q_OBJECT
public:
    enum class Method {
        Get,
        Post
    };

    HttpController(const RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

    static QString requireParameter(const HttpDataPtr& data, const QString& parameterName);
    static HttpPromise handleAsync(HttpDataPtr data, const std::function<HttpDataPtr()>& block);
    static QString renderStatusPage(const QString& title, const QString& body);
    static QString getRequestHost(const HttpRequest& request);

protected:
    template <typename T>
    void addRoute(Method method, QString pathRx, T* instance, HttpPromise (T::*handler)(HttpDataPtr data))
    {
        return addRoute(method, pathRx, std::bind(handler, instance, std::placeholders::_1));
    }

    void addRoute(Method method, QString pathRx, std::function<HttpPromise(HttpDataPtr)> handler);

    virtual HttpPromise handleError(HttpDataPtr data, const std::exception& e);

private:
    RequestHandlerPtr requestHandler;
};
