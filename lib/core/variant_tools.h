#pragma once

#include <QVariant>

namespace Core {

template <typename T>
T variantAs(const QVariant&);

template <typename T>
struct AsMarker { };

template <typename T>
inline T operator>>(const QVariant& v, const AsMarker<T>& m)
{
    return Core::variantAs<T>(v);
}

template <typename T>
AsMarker<T> as()
{
    return AsMarker<T> {};
}

}
