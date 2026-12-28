#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // Base of every object held by the ServiceRegistry.
    class Service
    {
    public:
        virtual ~Service() = default;

        // Returns false to abort application startup. A service that fails here
        // must leave nothing to clean up: Shutdown is not called for it.
        virtual bool Initialize() { return true; }
        virtual void Shutdown() noexcept {}
    };
}
