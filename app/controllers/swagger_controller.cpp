#include "swagger_controller.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/yaml_tools.h>

SwaggerController::SwaggerController(const HTTP::RequestHandlerPtr& requestHandler, bool sslEnabled)
    : BaseStaticController("/static", requestHandler)
    , sslEnabled(sslEnabled)
{
    addRoute(Method::Get, "/swagger/openapi.json", {}, this, &SwaggerController::handleOpenApi);
    addStaticRoute(Method::Get, "/swagger/**", false);
}

QMap<QString, QString> SwaggerController::createVars(const QString& baseUrl)
{
    QMap<QString, QString> m;
    m["version"] = QCoreApplication::applicationVersion();
    m["baseUrl"] = baseUrl;
    return m;
}

QString applyVars(const QString& s, const QMap<QString, QString>& vars)
{
    static QRegularExpression rx("{{(.+)}}");

    QString copy = s;
    int offset = 0;

    while (true) {
        auto m = rx.match(copy, offset);
        if (!m.hasMatch())
            break;
        auto name = m.captured(1).trimmed();
        if (!vars.contains(name))
            throw Core::InternalErrorException(
                QString("<c205343e> YAML template contains unknown variable: %1").arg(name));
        auto value = vars[name];
        copy.replace(m.capturedStart(0), m.capturedLength(0), value);
        offset = m.capturedStart(0) + 1;
    }

    return copy;
}

HttpPromise SwaggerController::handleOpenApi(HttpDataPtr data)
{
    QFile f(":/static/openapi.yaml");
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException("<6e95c5ce> Cannot open openapi.yaml");

    auto vars = createVars(getRequestHost(*data->request, sslEnabled));

    auto yamlText = QString::fromUtf8(f.readAll());
    auto processedYaml = applyVars(yamlText, vars).toStdString();
    auto yaml = YAML::Load(processedYaml);
    auto v = Core::convertYamlNodeToQVariant(yaml);
    auto json = QJsonDocument::fromVariant(v);
    data->response->setStatus(HttpStatus::Ok, json);

    return HttpPromise::resolve(data);
}
