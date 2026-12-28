#pragma once

#include <PCH/PCH.h>
#include <Core/Services/Service.h>

namespace Quoin
{
    // Holds one service per registered type. Ownership is shared with callers.
    // Services initialize in registration order, shut down and are released in
    // reverse order. Registration is closed while services are initialized.
    class ServiceRegistry
    {
    public:
        ServiceRegistry() = default;
        ~ServiceRegistry();

        ServiceRegistry(const ServiceRegistry&) = delete;
        ServiceRegistry& operator=(const ServiceRegistry&) = delete;

        // TService is the lookup key, so register an implementation under its
        // interface with Register<Interface>(Implementation).
        // Fails on null, on a duplicate type, or once initialization has begun.
        template <typename TService>
        bool Register(std::shared_ptr<TService> Instance)
        {
            static_assert(std::is_base_of_v<Service, TService>, "TService must derive from Service");
            return Add(typeid(TService), std::move(Instance));
        }

        // Returns null if no service is registered under TService.
        template <typename TService>
        std::shared_ptr<TService> Find() const
        {
            return std::static_pointer_cast<TService>(FindByType(typeid(TService)));
        }

        // If a service returns false or throws, the ones already initialized are
        // shut down again.
        bool InitializeAll();
        void ShutdownAll() noexcept;

        // Releases every service. Shuts them down first if needed.
        // Ignored while InitializeAll or ShutdownAll is running.
        void Clear() noexcept;

        std::size_t GetCount() const noexcept { return Entries.size(); }
        bool IsInitialized() const noexcept { return Phase == RegistryPhase::Initialized; }

    private:
        enum class RegistryPhase
        {
            Open,
            Initializing,
            Initialized,
            ShuttingDown
        };

        struct ServiceEntry
        {
            std::type_index Type;
            std::shared_ptr<Service> Instance;
        };

        bool Add(std::type_index Type, std::shared_ptr<Service> Instance);
        std::shared_ptr<Service> FindByType(std::type_index Type) const;
        void ShutdownFirst(std::size_t Count) noexcept;

        std::vector<ServiceEntry> Entries;
        RegistryPhase Phase = RegistryPhase::Open;
    };
}
