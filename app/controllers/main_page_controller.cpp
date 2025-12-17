#include "main_page_controller.h"

#include <lib/core/http_tools.h>

MainPageController::MainPageController(const HTTP::RequestHandlerPtr& requestHandler)
    : HTTP::Controller(requestHandler)
{
    addRoute(Method::Get, "", {}, this, &MainPageController::mainPage);
}

HttpPromise MainPageController::mainPage(HttpDataPtr data)
{
    auto basePath = getBasePath(data);

    QStringList sl;
    sl << "<p>" << tr("This is a cryptographic service with the following features:") << "</p>" << "<ul>" << "<li>"
       << tr("sign binary and text data") << "</li>" << "<li>" << tr("verify signature of signed data") << "</li>"
       << "<li>" << tr("calculate digest (hash)") << "</li>" << "<li>"
       << tr("sign XML with XMLDSig algorithm and SMEV specific") << "</li>" << "<li>" << tr("getting certificate info")
       << "</li>" << "</ul>" << "<p>" << tr("Enabled options:") << "</p>" << "<ul>"
#ifdef USE_OPENSSL
       << "<li>" << tr("OpenSSL provider") << "</li>"
#endif
#ifdef USE_CRYPTOPRO
       << "<li>" << tr("CSP provider (CryproPro)") << "</li>"
#endif
#ifdef USE_CRYPTOPRO_DSS
       << "<li>" << tr("CryproPro DSS") << "</li>"
#endif
#ifdef USE_OPENTELEMETRY
       << "<li>" << tr("Metrics (OpenTelemetry)") << "</li>"
#endif
#ifdef USE_SQL_STORAGE
       << "<li>" << tr("SQL storage support") << "</li>"
#endif
#ifdef USE_REDIS_STORAGE
       << "<li>" << tr("REDIS storage support") << "</li>"
#endif
#ifdef USE_NOTARIUS
       << "<li>" << tr("Notarius emulation support") << "</li>"
#endif
       << "</ul>" << QString("<p><a href=\"%1\">").arg(Core::joinPath(basePath, "swagger/")) << tr("Open API")
       << "</a></p>";

    data->response->setStatus(HttpStatus::Ok, renderStatusPage(tr("Signer"), sl.join(""), basePath), "text/html");
    return HttpPromise::resolve(data);
}
