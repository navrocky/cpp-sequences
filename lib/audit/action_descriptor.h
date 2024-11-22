#pragma once

#include <vector>

#include <QString>

namespace Audit {

enum class AttrType {
    BOOL,
    INT,
    FLOAT,
    STRING,
    OBJECT,
};

struct ActionAttrDescriptor {
    QString name;
    QString title;
    AttrType type;
};

using ActionAttrDescriptors = std::vector<ActionAttrDescriptor>;

struct ActionDescriptor {
    QString name;
    QString title;
};

class ActionsRegistrar {
public:
    ActionsRegistrar(const ActionDescriptor& d);
};

class AttributeRegistrar {
public:
    AttributeRegistrar(const ActionAttrDescriptor& a);
};

#define AUDIT_DEFINE_ACTION(NAME, TITLE)                  \
    static const Audit::ActionDescriptor NAME##_DESCR = { \
        .name = QString(#NAME).toLower(),                 \
        .title = TITLE,                                   \
    };                                                    \
    static const Audit::ActionsRegistrar __##NAME##_registrar(NAME##_DESCR);

#define AUDIT_DECLARE_ATTR(NAME) extern const Audit::ActionAttrDescriptor NAME##_ATTR;

#define AUDIT_DEFINE_ATTR(NAME, TITLE, TYPE)          \
    const Audit::ActionAttrDescriptor NAME##_ATTR = { \
        .name = QString(#NAME).toLower(),             \
        .title = TITLE,                               \
        .type = TYPE,                                 \
    };                                                \
    static const Audit::AttributeRegistrar __##NAME##_registrar(NAME##_ATTR);

const std::vector<ActionDescriptor>& getAllActions();
const std::vector<ActionAttrDescriptor>& getAllAttributes();

}
