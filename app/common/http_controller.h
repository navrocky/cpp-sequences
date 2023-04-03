#pragma once

#include "request_handler.h"

class HttpController : public QObject {
    Q_OBJECT
public:
    enum class Method {
        GET,
        POST
    };

    HttpController(RequestHandler* requestHandler, QObject* parent = nullptr);

    static QString requireParameter(const HttpDataPtr& data, const QString& parameterName);
    static HttpPromise handleAsync(HttpDataPtr data, const std::function<HttpDataPtr()>& block);
    static QString renderStatusPage(const QString& title, const QString& body);

protected:
    template <typename T>
    void addRoute(Method method, QString pathRx, T* instance, HttpPromise (T::*handler)(HttpDataPtr data))
    {
        return addRoute(method, pathRx, std::bind(handler, instance, std::placeholders::_1));
    }

    void addRoute(Method method, QString pathRx, std::function<HttpPromise(HttpDataPtr)> handler);

    virtual HttpPromise handleError(HttpDataPtr data, const std::exception& e);

private:
    RequestHandler* requestHandler;
};
