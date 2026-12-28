#pragma once

#include <PCH/PCH.h>
#include <Core/Events/Event.h>
#include <Core/Project/Project.h>

namespace Quoin
{
    struct ProjectOpenedEvent : Event
    {
        explicit ProjectOpenedEvent(ProjectMetadata InMetadata) : Metadata(std::move(InMetadata)) {}
        ProjectMetadata Metadata;
    };

    struct ProjectClosedEvent : Event
    {
        explicit ProjectClosedEvent(ProjectMetadata InMetadata) : Metadata(std::move(InMetadata)) {}
        ProjectMetadata Metadata;
    };
}
