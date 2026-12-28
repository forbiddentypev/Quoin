#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // Base of every event. Delivery is matched on the exact dynamic type.
    struct Event
    {
        virtual ~Event() = default;
    };
}
