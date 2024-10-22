#pragma once

#include <QObject>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpRequestHandler.h>
#include <lib/3rdparty/http-server/httpRequestRouter.h>
#pragma GCC diagnostic pop

#include <lib/core/context.h>

#include "definitions.h"
#include "parameters.h"
#include "request_handler.h"

namespace HTTP {

class Controller : public QObject {
    Q_OBJECT
public:
    enum class Method {
        Get,
        Post,
        Put,
        Patch,
        Delete
    };

    struct Opts {
        QString basePath;
    };

    Controller(const RequestHandlerPtr& requestHandler, const Opts& opts = Opts());

    static HttpPromise handleAsync(const std::function<HttpDataPtr()>& block);
    static QString renderStatusPage(const QString& title, const QString& body);
    // static QString getRequestHost(const HttpRequest& request, bool sslEnabled);

    // static QString tryGetStrParameter(const HttpDataPtr& data, const QString& name);
    // static QString requireStrParameter(const HttpDataPtr& data, const QString& name);
    // static QByteArray requireDataParameter(const HttpDataPtr& data, const QString& name);

    static RequiredParameter requireParameter(const HttpDataPtr& data, const QString& name);
    static OptionalParameter optParameter(const HttpDataPtr& data, const QString& name);

protected:
    template <typename T>
    void addRoute(Method method, QString path, const RequestHandler::RouteOpts& routeOpts, T* instance,
        HttpPromise (T::*handler)(HttpDataPtr data))
    {
        return addRoute(method, path, routeOpts, std::bind(handler, instance, std::placeholders::_1));
    }

    void addRoute(Method method, QString path, const RequestHandler::RouteOpts& routeOpts,
        std::function<HttpPromise(HttpDataPtr)> handler);

    virtual HttpPromise handleError(HttpDataPtr data, const std::exception& e);

    HttpStatus codeToStatus(const QString& code);

    ContextPtr getCtx(const HttpDataPtr& data);

private:
    RequestHandlerPtr requestHandler;
    Opts opts;
};

QString getRequestHost(const HttpRequest& request, bool sslEnabled);

}
