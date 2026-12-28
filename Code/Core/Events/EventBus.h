#pragma once

#include <PCH/PCH.h>
#include <Core/Events/Event.h>

namespace Quoin
{
    struct EventBusState;
    struct EventHandlerEntry;

    // Owns one event subscription and cancels it on destruction.
    // Safe to outlive the EventBus that created it.
    class Subscription
    {
    public:
        Subscription() = default;
        Subscription(std::weak_ptr<EventBusState> InState, std::type_index InType,
                     std::weak_ptr<EventHandlerEntry> InEntry);
        ~Subscription();

        Subscription(const Subscription&) = delete;
        Subscription& operator=(const Subscription&) = delete;
        Subscription(Subscription&& Other) noexcept;
        Subscription& operator=(Subscription&& Other) noexcept;

        void Reset() noexcept;
        bool IsActive() const noexcept;

    private:
        std::weak_ptr<EventBusState> State;
        std::type_index Type{typeid(void)};
        std::weak_ptr<EventHandlerEntry> Entry;
    };

    // Synchronous, single-threaded publish/subscribe.
    // Handlers run in subscription order. During a Publish call, a handler added
    // by another handler first runs on the next publish, and a cancelled handler
    // is not called again.
    class EventBus
    {
    public:
        EventBus();
        ~EventBus();

        EventBus(const EventBus&) = delete;
        EventBus& operator=(const EventBus&) = delete;

        // Returns an inactive Subscription if Handler is empty.
        // Discarding the result cancels the subscription immediately.
        template <typename TEvent>
        [[nodiscard]] Subscription Subscribe(std::function<void(const TEvent&)> Handler)
        {
            static_assert(std::is_base_of_v<Event, TEvent> && !std::is_same_v<Event, TEvent>,
                          "TEvent must be a type derived from Event");
            if (!Handler)
            {
                return Subscription();
            }
            return AddHandler(typeid(TEvent), [Callback = std::move(Handler)](const Event& Published)
            {
                Callback(static_cast<const TEvent&>(Published));
            });
        }

        // An exception thrown by a handler propagates and stops delivery.
        void Publish(const Event& Published) const;

        std::size_t GetSubscriberCount(std::type_index Type) const noexcept;

    private:
        Subscription AddHandler(std::type_index Type, std::function<void(const Event&)> Handler);

        std::shared_ptr<EventBusState> State;
    };
}
