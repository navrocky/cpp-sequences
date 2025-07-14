#include "path.h"

#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/parser_stream.h>

namespace Config {
namespace {

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, checkNameRx, ("[A-Za-z0-9_]+"));

QString parseKey(Core::ParserStream& st)
{
    auto s = st.readString([](auto ch) { return ch != '.'; });
    if (s.isEmpty())
        st.throwError("<a4427e02> Expected key");
    if (!checkNameRx->match(s).hasMatch())
        st.throwError(QString("<3608766c> Key does not match a pattern '%1': %2").arg(checkNameRx->pattern(), s));
    return s;
}

bool tryParseIndex(Core::ParserStream& st, int& index)
{
    bool ok;
    int oldPtr = st.ptr;
    index = st.readString([](auto ch) { return ch != '.'; }).toInt(&ok);
    if (!ok) {
        st.ptr = oldPtr;
        return false;
    }
    return true;
}
}

Path::Path(Items&& items)
    : d(new Body {
          .items = std::move(items),
      })
{
}

Path::Path()
    : d(new Body)
{
}

Path::Path(const Path& other)
    : d(other.d)
{
}

Path::Path(Path&& p)
    : d(std::move(p.d))
{
}

Path Path::parse(const QString& s)
{
    try {
        Items items;
        Core::ParserStream st(s);
        while (true) {
            int index;
            if (tryParseIndex(st, index)) {
                items.push_back(Index { index });
            } else {
                items.push_back(Key { parseKey(st) });
            }
            if (!st.tryToken("."))
                break;
        }
        if (!st.isFinished())
            st.throwError("<bd3f8b3c> Some garbage at the end");
        return Path(std::move(items));
    } catch (const std::exception& e) {
        std::throw_with_nested(
            Core::IllegalArgumentException(QString("<1b1d1a91> Path parsing error: %1, path='%2'").arg(e.what(), s)));
    }
}

Path Path::operator+(const Path& other) const
{
    auto result = items();
    const auto& otherItems = other.items();
    result.insert(result.end(), otherItems.begin(), otherItems.end());
    return Path(std::move(result));
}

void Path::operator=(const Path& other) { d = other.d; }

QString Path::toString() const
{
    QStringList sl;
    for (const auto& it : d->items) {
        if (std::holds_alternative<Key>(it))
            sl << std::get<Key>(it).value;
        else if (std::holds_alternative<Index>(it))
            sl << QString::number(std::get<Index>(it).value);
        else
            throw Core::InternalErrorException("<d645a6ee>");
    }
    return sl.join(".");
}
}
