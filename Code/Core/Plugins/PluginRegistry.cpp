#include <PCH/PCH.h>
#include <Core/Plugins/PluginRegistry.h>

namespace Quoin
{
    PluginRegistry::~PluginRegistry()
    {
        DeactivateAll();
        while (!Plugins.empty())
        {
            Plugins.pop_back();
        }
    }

    bool PluginRegistry::Register(std::unique_ptr<Plugin> Instance)
    {
        if (Phase != PluginPhase::Inactive || !Instance)
        {
            return false;
        }
        const std::string& Id = Instance->GetMetadata().Id;
        if (Id.empty() || Find(Id))
        {
            return false;
        }
        Plugins.push_back(std::move(Instance));
        return true;
    }

    Plugin* PluginRegistry::Find(std::string_view Id) const noexcept
    {
        for (const auto& Instance : Plugins)
        {
            if (Instance->GetMetadata().Id == Id)
            {
                return Instance.get();
            }
        }
        return nullptr;
    }

    bool PluginRegistry::ActivateAll(PluginContext& Context)
    {
        if (Phase != PluginPhase::Inactive)
        {
            return Phase == PluginPhase::Active;
        }

        Phase = PluginPhase::Activating;
        std::size_t Ready = 0;
        try
        {
            while (Ready < Plugins.size() && Plugins[Ready]->Activate(Context))
            {
                ++Ready;
            }
        }
        catch (...)
        {
            DeactivateFirst(Ready);
            throw;
        }

        if (Ready != Plugins.size())
        {
            DeactivateFirst(Ready);
            return false;
        }

        Phase = PluginPhase::Active;
        return true;
    }

    void PluginRegistry::DeactivateAll() noexcept
    {
        if (Phase == PluginPhase::Active)
        {
            DeactivateFirst(Plugins.size());
        }
    }

    void PluginRegistry::DeactivateFirst(std::size_t Count) noexcept
    {
        Phase = PluginPhase::Deactivating;
        while (Count > 0)
        {
            Plugins[--Count]->Deactivate();
        }
        Phase = PluginPhase::Inactive;
    }
}
