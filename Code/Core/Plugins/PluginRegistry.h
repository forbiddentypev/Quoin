#pragma once

#include <PCH/PCH.h>
#include <Core/Plugins/Plugin.h>

namespace Quoin
{
    // Owns statically linked plugins. Activation follows registration order and
    // deactivation reverses it. Loading shared libraries is not supported.
    class PluginRegistry
    {
    public:
        PluginRegistry() = default;
        ~PluginRegistry();

        PluginRegistry(const PluginRegistry&) = delete;
        PluginRegistry& operator=(const PluginRegistry&) = delete;

        // Fails on null, an empty or duplicate Id, or while plugins are active.
        bool Register(std::unique_ptr<Plugin> Instance);
        Plugin* Find(std::string_view Id) const noexcept;

        // If a plugin returns false or throws, the ones already activated are
        // deactivated again.
        bool ActivateAll(PluginContext& Context);
        void DeactivateAll() noexcept;

        std::size_t GetCount() const noexcept { return Plugins.size(); }
        bool IsActive() const noexcept { return Phase == PluginPhase::Active; }

    private:
        enum class PluginPhase
        {
            Inactive,
            Activating,
            Active,
            Deactivating
        };

        void DeactivateFirst(std::size_t Count) noexcept;

        std::vector<std::unique_ptr<Plugin>> Plugins;
        PluginPhase Phase = PluginPhase::Inactive;
    };
}
