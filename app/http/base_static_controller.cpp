#include "base_static_controller.h"

#include <lib/core/exception.h>

#include "tools.h"

namespace HTTP {

BaseStaticController::BaseStaticController(const QString& resourcesPath, const RequestHandlerPtr& requestHandler)
    : Controller(requestHandler)
    , resourcesPath(resourcesPath)
{
}

void BaseStaticController::addStaticRoute(Method method, QString pathRx, bool protectedMethod)
{
    addRoute(method, pathRx, { .protectedMethod = protectedMethod }, this, &BaseStaticController::handleStatic);
}

QString concatPaths(const QString& p1, const QString& p2)
{
    if (p1.size() == 0 || p2.size() == 0)
        return p1 + p2;
    if (p1[p1.size() - 1] != "/" && p2[0] != "/")
        return p1 + "/" + p2;
    return p1 + p2;
}

bool tryOpenFile(const QString& path, const QString& fileName, QFile& f)
{
    auto fullPath = concatPaths(path, fileName);
    if (!QFileInfo(fullPath).isFile())
        return false;

    f.setFileName(fullPath);
    if (!f.open(QFile::ReadOnly))
        return false;

    return f.isReadable();
}

QString mimeFromFile(const QFile& f)
{
    auto ext = QFileInfo(f.fileName()).suffix().toLower();
    if (ext == "html")
        return "text/html";
    if (ext == "js")
        return "text/javascript";
    if (ext == "css")
        return "text/css";
    if (ext == "png")
        return "image/png";
    if (ext == "svg")
        return "image/svg+xml";
    return "application/octet-stream";
}

HttpPromise BaseStaticController::handleStatic(HttpDataPtr data)
{
    auto path = removeBasePath(data->request->uri().path(), getBasePath(data));
    auto resourcePath = ":" + concatPaths(resourcesPath, path);

    QFile f;
    if (!tryOpenFile(resourcePath, "", f))
        if (!tryOpenFile(resourcePath, "index.html", f))
            throw Core::NotFoundException(QString("<bc2c3078> Resource not found: %1").arg(path));

    auto response = data->response;
    response->setStatus(HttpStatus::Ok);
    response->sendFile(&f, mimeFromFile(f));

    return HttpPromise::resolve(data);
}

}
