#pragma once

#include <memory>
#include <vector>

#include "document.h"

namespace XML {

struct TransformInput {
    const Document& document;
    const Element& element;
    QByteArray transformed;
};

class Transform {
public:
    virtual ~Transform() { }
    virtual QByteArray transform(const TransformInput& input) const = 0;
};
using TransformPtr = std::shared_ptr<Transform>;

class Transforms {
public:
    QByteArray transform(const Element& element) const;

    void add(const TransformPtr& transform);

    template <typename T, typename... Args>
    void add(Args... args)
    {
        add(std::make_shared<T, Args...>(args...));
    }

private:
    std::vector<TransformPtr> transforms;
};

}
