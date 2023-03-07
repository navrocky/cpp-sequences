#include "provider_factory.h"

#include <lib/core/exception.h>

namespace Crypto {

ProviderPtr ProviderFactory::build(const QString& name, const Core::Config& config) const
{
    auto it = providers.find(name.toStdString());
    if (it == providers.end())
        throw Core::Exception(QString("<3ee36783> Unknown provider: %1").arg(name));
    return it->second(config);
}

}
