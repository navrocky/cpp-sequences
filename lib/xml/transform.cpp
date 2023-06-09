#include "transform.h"

namespace XML {

void Transforms::add(const TransformPtr& transform) { transforms.push_back(transform); }

QByteArray Transforms::transform(const Element& element) const
{
    Document doc(element.getDocument(), false);
    TransformInput input { doc, element };
    for (const auto& t : transforms) {
        input.transformed = t->transform(input);
    }
    return input.transformed;
}

}
