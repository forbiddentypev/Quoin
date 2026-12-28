#pragma once

#include <PCH/PCH.h>
#include <Core/Configuration/ConfigurationStore.h>
#include <Core/Events/EventBus.h>
#include <Core/Services/ServiceRegistry.h>

namespace Quoin
{
    struct PluginMetadata
    {
        std::string Id;
        std::string Name;
        std::string Version;
        std::string Description;
    };

    // What a plugin may use. The references stay valid until Deactivate returns.
    struct PluginContext
    {
        EventBus& Events;
        const ServiceRegistry& Services;
        ConfigurationStore& Configuration;
    };

    class Plugin
    {
    public:
        virtual ~Plugin() = default;

        virtual const PluginMetadata& GetMetadata() const noexcept = 0;

        // Returns false to abort startup. A plugin that fails here must leave
        // nothing to clean up: Deactivate is not called for it.
        virtual bool Activate(PluginContext& Context) = 0;
        virtual void Deactivate() noexcept = 0;
    };
}
