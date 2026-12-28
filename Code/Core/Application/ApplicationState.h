#pragma once

#include <PCH/PCH.h>
#include <Core/Events/Event.h>

namespace Quoin
{
    enum class ApplicationState
    {
        Created,
        Initializing,
        Initialized,
        Running,
        ShuttingDown,
        Stopped
    };

    struct ApplicationStateChangedEvent : Event
    {
        ApplicationStateChangedEvent(ApplicationState InPrevious, ApplicationState InCurrent)
            : Previous(InPrevious), Current(InCurrent)
        {
        }

        ApplicationState Previous;
        ApplicationState Current;
    };
}
