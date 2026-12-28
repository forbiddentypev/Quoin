#include <PCH/PCH.h>
#include <Core/Services/ServiceRegistry.h>

namespace Quoin
{
    ServiceRegistry::~ServiceRegistry()
    {
        Clear();
    }

    bool ServiceRegistry::InitializeAll()
    {
        if (Phase != RegistryPhase::Open)
        {
            return Phase == RegistryPhase::Initialized;
        }

        Phase = RegistryPhase::Initializing;
        std::size_t Ready = 0;
        try
        {
            while (Ready < Entries.size() && Entries[Ready].Instance->Initialize())
            {
                ++Ready;
            }
        }
        catch (...)
        {
            ShutdownFirst(Ready);
            throw;
        }

        if (Ready != Entries.size())
        {
            ShutdownFirst(Ready);
            return false;
        }

        Phase = RegistryPhase::Initialized;
        return true;
    }

    void ServiceRegistry::ShutdownAll() noexcept
    {
        if (Phase == RegistryPhase::Initialized)
        {
            ShutdownFirst(Entries.size());
        }
    }

    void ServiceRegistry::Clear() noexcept
    {
        ShutdownAll();
        if (Phase != RegistryPhase::Open)
        {
            return;
        }
        while (!Entries.empty())
        {
            // Detach before releasing so a destructor sees a consistent registry.
            const std::shared_ptr<Service> Released = std::move(Entries.back().Instance);
            Entries.pop_back();
        }
    }

    bool ServiceRegistry::Add(std::type_index Type, std::shared_ptr<Service> Instance)
    {
        if (Phase != RegistryPhase::Open || !Instance || FindByType(Type))
        {
            return false;
        }
        Entries.push_back({Type, std::move(Instance)});
        return true;
    }

    std::shared_ptr<Service> ServiceRegistry::FindByType(std::type_index Type) const
    {
        for (const ServiceEntry& Entry : Entries)
        {
            if (Entry.Type == Type)
            {
                return Entry.Instance;
            }
        }
        return nullptr;
    }

    void ServiceRegistry::ShutdownFirst(std::size_t Count) noexcept
    {
        Phase = RegistryPhase::ShuttingDown;
        while (Count > 0)
        {
            Entries[--Count].Instance->Shutdown();
        }
        Phase = RegistryPhase::Open;
    }
}
