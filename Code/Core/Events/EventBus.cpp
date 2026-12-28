#include <PCH/PCH.h>
#include <Core/Events/EventBus.h>

namespace Quoin
{
    struct EventHandlerEntry
    {
        std::function<void(const Event&)> Handler;
        bool Active = true;
    };

    struct EventBusState
    {
        std::unordered_map<std::type_index, std::vector<std::shared_ptr<EventHandlerEntry>>> Handlers;
    };

    Subscription::Subscription(std::weak_ptr<EventBusState> InState, std::type_index InType,
                               std::weak_ptr<EventHandlerEntry> InEntry)
        : State(std::move(InState)), Type(InType), Entry(std::move(InEntry))
    {
    }

    Subscription::~Subscription()
    {
        Reset();
    }

    Subscription::Subscription(Subscription&& Other) noexcept
        : State(std::move(Other.State)), Type(Other.Type), Entry(std::move(Other.Entry))
    {
    }

    Subscription& Subscription::operator=(Subscription&& Other) noexcept
    {
        if (this != &Other)
        {
            Reset();
            State = std::move(Other.State);
            Type = Other.Type;
            Entry = std::move(Other.Entry);
        }
        return *this;
    }

    void Subscription::Reset() noexcept
    {
        const std::shared_ptr<EventBusState> Bus = State.lock();
        const std::shared_ptr<EventHandlerEntry> Current = Entry.lock();
        State.reset();
        Entry.reset();

        if (!Bus || !Current)
        {
            return;
        }

        Current->Active = false;
        const auto Found = Bus->Handlers.find(Type);
        if (Found != Bus->Handlers.end())
        {
            std::erase(Found->second, Current);
        }
    }

    bool Subscription::IsActive() const noexcept
    {
        const std::shared_ptr<EventHandlerEntry> Current = Entry.lock();
        return !State.expired() && Current && Current->Active;
    }

    EventBus::EventBus()
        : State(std::make_shared<EventBusState>())
    {
    }

    EventBus::~EventBus()
    {
        // A handler may destroy the bus mid-publish; stop the remaining deliveries.
        for (auto& [Type, Entries] : State->Handlers)
        {
            for (const auto& Current : Entries)
            {
                Current->Active = false;
            }
        }
    }

    void EventBus::Publish(const Event& Published) const
    {
        const auto Found = State->Handlers.find(typeid(Published));
        if (Found == State->Handlers.end())
        {
            return;
        }

        // Iterate a copy so handlers may subscribe and unsubscribe freely.
        const std::vector<std::shared_ptr<EventHandlerEntry>> Snapshot = Found->second;
        for (const auto& Current : Snapshot)
        {
            if (Current->Active)
            {
                Current->Handler(Published);
            }
        }
    }

    std::size_t EventBus::GetSubscriberCount(std::type_index Type) const noexcept
    {
        const auto Found = State->Handlers.find(Type);
        return Found == State->Handlers.end() ? 0 : Found->second.size();
    }

    Subscription EventBus::AddHandler(std::type_index Type, std::function<void(const Event&)> Handler)
    {
        auto Current = std::make_shared<EventHandlerEntry>();
        Current->Handler = std::move(Handler);
        State->Handlers[Type].push_back(Current);
        return Subscription(State, Type, Current);
    }
}
