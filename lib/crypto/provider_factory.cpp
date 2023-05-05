#include "provider_factory.h"

#include <lib/core/exception.h>

namespace Crypto {

ProviderPtr ProviderFactory::build(const QString& name, const Core::ConfigNode& config) const
{
    auto it = providers.find(name.toStdString());
    if (it == providers.end()) {
        QStringList sl;
        for (const auto& p : providers) {
            sl << QString::fromStdString(p.first);
        }
        throw Core::Exception(Core::StdError::IllegalArgument,
            QString("<3ee36783> Unknown provider: %1, supported providers: %2").arg(name, sl.join(", ")));
    }
    return it->second(config);
}

}
