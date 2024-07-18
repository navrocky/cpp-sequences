#include "id_generator.h"

#include <QUuid>

namespace Core {

QString UuidIdGenerator::generate() const
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).replace("-", "");
}

}
