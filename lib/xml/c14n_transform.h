#pragma once

#include "transform.h"

namespace XML {

class C14NTransform : public Transform
{
public:
    QByteArray transform(const TransformInput& input) const override;
};

}

