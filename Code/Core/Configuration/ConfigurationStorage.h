#pragma once

#include <PCH/PCH.h>
#include <Core/Configuration/ConfigurationStore.h>

namespace Quoin
{
    // Persistence boundary for configuration.
    class ConfigurationStorage
    {
    public:
        virtual ~ConfigurationStorage() = default;

        // Replaces Store's contents. Leaves Store unchanged on failure.
        virtual bool Load(ConfigurationStore& Store) const = 0;
        virtual bool Save(const ConfigurationStore& Store) const = 0;
    };
}
