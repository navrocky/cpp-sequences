#pragma once

#include <algorithm>
#include <memory>
#include <optional>
#include <set>
#include <tuple>

#include <QString>
#include <QStringList>

#include "exception.h"

///////////////////////////////////////////////////////////////////////////////
// int i = 10 >> let([](auto v){return v+1;}); // i == 11

// template <typename LetFunc>
// struct LetMarker {
//     using LetFuncType = LetFunc;
//     LetFunc letFunc;
// };

// template <typename LetFunc>
// inline LetMarker<LetFunc> let(LetFunc&& f)
// {
//     return LetMarker<LetFunc> { std::move(f) };
// }

// template <typename In, typename LetMarker,
//     typename Out = typename std::invoke_result<typename LetMarker::LetFuncType, In>::type>
// inline Out operator>>(const In& in, const LetMarker& m)
// {
//     return m.letFunc(in);
// }

///////////////////////////////////////////////////////////////////////////////
// QUrl() >> apply([](auto& url){url.setQuery("");})

// template <typename ApplyFunc>
// struct ApplyMarker {
//     ApplyFunc applyFunc;
// };

// template <typename ApplyFunc>
// inline ApplyMarker<ApplyFunc> apply(ApplyFunc&& f)
// {
//     return ApplyMarker<ApplyFunc> { std::move(f) };
// }

// template <typename In, typename ApplyMarker>
// inline In& operator>>(const In& in, const ApplyMarker& m)
// {
//     m.applyFunc(std::remove_const(in));
//     return in;
// }

///////////////////////////////////////////////////////////////////////////////
// Set intersection: set1 & set2, set1 &= set2

template <class T>
std::set<T> operator&(const std::set<T>& s1, const std::set<T>& s2)
{
    std::set<T> s;
    std::set_intersection(s1.begin(), s1.end(), s2.begin(), s2.end(), std::inserter(s, s.begin()));
    return s;
}

template <class T>
std::set<T> operator|(const std::set<T>& s1, const std::set<T>& s2)
{
    std::set<T> s;
    std::set_union(s1.begin(), s1.end(), s2.begin(), s2.end(), std::inserter(s, s.begin()));
    return s;
}

template <class T>
void operator|=(std::set<T>& s1, const std::set<T>& s2)
{
    s1 = s1 | s2;
}

template <class T>
void operator&=(std::set<T>& s1, const std::set<T>& s2)
{
    s1 = s1 & s2;
}

///////////////////////////////////////////////////////////////////////////////
// iterable >> joinToString(", ")

struct JoinToStringMarker {
    QString separator;
};

inline JoinToStringMarker joinToString(const QString& separator = "")
{
    return JoinToStringMarker { .separator = separator };
}

template <typename T>
QString toQString(const T&);

template <>
inline QString toQString<QString>(const QString& s)
{
    return s;
}

template <>
inline QString toQString<std::string>(const std::string& s)
{
    return QString::fromStdString(s);
}

template <typename T>
inline QString operator>>(const T& iterable, const JoinToStringMarker& marker)
{
    QStringList sl;
    for (const auto& v : iterable) {
        sl << toQString(v);
    }
    return sl.join(marker.separator);
}

///////////////////////////////////////////////////////////////////////////////
// set >> contains("a", "b")

template <typename... T>
struct SetContainsMarker {
    std::tuple<T...> values;
};

template <typename... T>
inline SetContainsMarker<T...> contains(const T&... values)
{
    return { .values = std::make_tuple(values...) };
}

template <std::size_t I = 0, typename FuncT, typename... Tp>
inline typename std::enable_if<I == sizeof...(Tp), void>::type tuple_for_each(const std::tuple<Tp...>&, FuncT)
{
}

template <std::size_t I = 0, typename FuncT, typename... Tp>
    inline typename std::enable_if < I<sizeof...(Tp), void>::type tuple_for_each(const std::tuple<Tp...>& t, FuncT f)
{
    f(std::get<I>(t));
    tuple_for_each<I + 1, FuncT, Tp...>(t, f);
}

template <typename T, typename... Args>
inline bool operator>>(const std::set<T>& s, const SetContainsMarker<Args...>& marker)
{
    auto result = false;
    tuple_for_each(marker.values, [&](const auto& v) { result |= s.find(v) != s.end(); });
    return result;
}

///////////////////////////////////////////////////////////////////////////////
// collection >> firstOrNull()

struct FirstOrNullMarker { };

inline FirstOrNullMarker firstOrNull() { return {}; }

template <typename Collection, typename R = typename Collection::value_type>
inline std::optional<R> operator>>(const Collection& s, const FirstOrNullMarker& marker)
{
    return !s.empty() ? std::optional<R>(*s.begin()) : std::nullopt;
}

///////////////////////////////////////////////////////////////////////////////
// collection >> first()

struct FirstMarker { };

inline FirstMarker first() { return {}; }

template <typename Collection, typename R = typename Collection::value_type>
inline R operator>>(const Collection& s, const FirstMarker& marker)
{
    if (s.empty())
        throw Core::InternalErrorException("<c8052eb9> Collection is empty");
    return *s.begin();
}

///////////////////////////////////////////////////////////////////////////////
// iterable >> mapToVector([](const auto& v) { return v+1; })

template <typename Func>
struct IterableMapToVectorMarker {
    Func transformFunction;
};

template <typename Func>
inline IterableMapToVectorMarker<Func> mapToVector(const Func& transformFunction)
{
    return { transformFunction };
}

template <typename Iterable, typename Func,
    typename V = typename std::invoke_result<Func, typename Iterable::value_type>::type>
inline std::vector<V> operator>>(const Iterable& iterable, const IterableMapToVectorMarker<Func>& marker)
{
    std::vector<V> result;
    for (const auto& v : std::as_const(iterable)) {
        result.push_back(marker.transformFunction(v));
    }
    return result;
}

///////////////////////////////////////////////////////////////////////////////
// iterable >> mapToVector([](const auto& v) { return v+1; })

template <typename Func>
struct IterableMapToSetMarker {
    Func transformFunction;
};

template <typename Func>
inline IterableMapToSetMarker<Func> mapToSet(const Func& transformFunction)
{
    return { transformFunction };
}

template <typename Iterable, typename Func,
    typename V = typename std::invoke_result<Func, typename Iterable::value_type>::type>
inline std::set<V> operator>>(const Iterable& iterable, const IterableMapToSetMarker<Func>& marker)
{
    std::set<V> result;
    for (const auto& v : std::as_const(iterable)) {
        result.insert(marker.transformFunction(v));
    }
    return result;
}

///////////////////////////////////////////////////////////////////////////////
// iterable >> filterToVector<ItemType>([](const auto& v) { return v+1; })

template <typename T>
struct IterableFilterToVectorMarker {
    std::function<bool(const T&)> predicate;
};

template <typename T>
inline IterableFilterToVectorMarker<T> filterToVector(const std::function<bool(const T&)>& predicate)
{
    return { predicate };
}

template <typename Iterable, typename V = typename Iterable::value_type>
inline std::vector<V> operator>>(const Iterable& iterable, const IterableFilterToVectorMarker<V>& marker)
{
    std::vector<V> result;
    for (const auto& v : iterable) {
        if (marker.predicate(v))
            result.push_back(v);
    }
    return result;
}

///////////////////////////////////////////////////////////////////////////////
// iterable >> toSet()

struct IterableToSetMarker { };

inline IterableToSetMarker toSet() { return {}; }

template <typename Iterable, typename T = typename Iterable::value_type>
inline std::set<T> operator>>(const Iterable& iterable, const IterableToSetMarker& marker)
{
    std::set<T> result;
    for (const auto& v : iterable) {
        result.insert(v);
    }
    return result;
}

///////////////////////////////////////////////////////////////////////////////
// iterable >> toVector()

struct IterableToVectorMarker { };

inline IterableToVectorMarker toVector() { return {}; }

template <typename Iterable, typename T = typename Iterable::value_type>
inline std::vector<T> operator>>(const Iterable& iterable, const IterableToVectorMarker& marker)
{
    std::vector<T> result;
    for (const auto& v : iterable) {
        result.push_back(v);
    }
    return result;
}

///////////////////////////////////////////////////////////////////////////////
// vector += vector
template <typename DstIterable, typename SrcIterable/*,
    typename std::enable_if<std::is_member_function_pointer<decltype(&DstIterable::insert)>::value, bool> = false*/>
void operator+=(DstIterable& dst, const SrcIterable& src)
{
    dst.insert(dst.end(), src.begin(), src.end());
}

///////////////////////////////////////////////////////////////////////////////
// REQUIRE_PTR(dbConnectionPtr)

template <typename T>
void checkRequiredPtr(const char* name, const std::shared_ptr<T>& ptr)
{
    if (!ptr)
        throw Core::ArgumentRequiredException(QString("<a6d76f8f> Require parameter: %1").arg(name));
}

#define REQUIRE_PTR(x) checkRequiredPtr(#x, x)

///////////////////////////////////////////////////////////////////////////////
// optional >> value_or_throw([](){return std::exception})

template <typename Func>
struct ValueOrThrowParams {
    Func func;
};

template <typename Func>
inline ValueOrThrowParams<Func> valueOrThrow(Func&& func)
{
    return { std::move(func) };
}

template <typename T, typename Func>
T operator>>(const std::optional<T>& v, const ValueOrThrowParams<Func>& params)
{
    if (v.has_value())
        return v.value();
    throw params.func();
}
