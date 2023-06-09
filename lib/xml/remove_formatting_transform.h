#pragma once

#include "transform.h"

namespace XML {

class RemoveFormattingTransform : public Transform {
public:
    QByteArray transform(const TransformInput& input) const override;
};

}
