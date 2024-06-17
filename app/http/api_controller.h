#pragma once

#include "controller.h"

namespace HTTP {

class ApiController : public Controller {
    Q_OBJECT
public:
    ApiController(const RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

    QString tryGetStrParameter(const HttpDataPtr& data, const QString& name) const;
    QString requireStrParameter(const HttpDataPtr& data, const QString& name) const;
    QByteArray requireDataParameter(const HttpDataPtr& data, const QString& name) const;

protected:
    HttpPromise handleError(HttpDataPtr data, const std::exception& e) override;
};

}
