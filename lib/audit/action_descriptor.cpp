#include "action_descriptor.h"

#include <QGlobalStatic>

namespace Audit {

Q_GLOBAL_STATIC(std::vector<ActionDescriptor>, actions)
Q_GLOBAL_STATIC(std::vector<ActionAttrDescriptor>, attributes);

ActionsRegistrar::ActionsRegistrar(const ActionDescriptor& d) { actions->push_back(d); }

const std::vector<ActionDescriptor>& getAllActions() { return *actions; }

AttributeRegistrar::AttributeRegistrar(const ActionAttrDescriptor& a) { attributes->push_back(a); }

const std::vector<ActionAttrDescriptor>& getAllAttributes() { return *attributes; }
}
