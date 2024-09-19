#pragma once

#include <QVariant>

namespace Core {

class QVariantWalker {
public:
    QVariantWalker(const QVariant& v, const QString& basePath = QString());

    QVariantWalker walk(const QString& path) const;
    inline QVariantWalker operator[](const QString& path) const { return walk(path); }

    QString asString() const;
    int32_t asInt32() const;
    uint32_t asUInt32() const;
    QVariantList asList() const;
    QVariantMap asMap() const;

    template <typename T, typename Mapper>
    std::vector<T> mapList(const Mapper& mapper)
    {
        auto list = asList();
        std::vector<T> res;
        res.reserve(list.size());
        for (int i = 0; i < list.size(); i++) {
            res.push_back(mapper(QVariantWalker(list[i], joinPath(basePath, QString::number(i)))));
        }
        return res;
    }

    template <typename T, typename Mapper>
    T mapObj(const Mapper& mapper)
    {
        return mapper(*this);
    }

private:
    QString joinPath(const QString& left, const QString& right) const;

    QVariant v;
    QString basePath;
};

}
