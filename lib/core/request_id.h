#pragma once

#include <QString>

namespace Core {

class RequestId {
public:
    RequestId();
    explicit RequestId(const QString& id);
    const QString& getId() const { return id_; }

    static RequestId generate();

private:
    QString id_;
};

}

QDebug operator<<(QDebug d, const Core::RequestId& requestId);
