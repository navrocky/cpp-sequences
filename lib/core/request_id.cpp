#include "request_id.h"

#include <QDebug>
#include <QUuid>

namespace Core {

RequestId::RequestId() { }

RequestId::RequestId(const QString& id)
    : id_(id)
{
}

RequestId RequestId::generate()
{
    auto id = QUuid::createUuid().toString(QUuid::Id128);
    return RequestId(id);
}
}

QDebug operator<<(QDebug d, const Core::RequestId& requestId)
{
    return d << QString("{%1}").arg(requestId.getId()).toStdString().c_str();
}
