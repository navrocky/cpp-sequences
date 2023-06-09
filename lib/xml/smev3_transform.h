#pragma once

#include "transform.h"

namespace XML {

class Smev3Transform : public Transform {
public:
    QByteArray transform(const TransformInput& input) const override;
};

}
