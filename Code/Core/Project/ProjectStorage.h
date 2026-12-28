#pragma once

#include <PCH/PCH.h>
#include <Core/Project/Project.h>

namespace Quoin
{
    // Persistence boundary for projects. No on-disk format is defined yet.
    class ProjectStorage
    {
    public:
        virtual ~ProjectStorage() = default;

        virtual std::optional<ProjectMetadata> Load(const std::filesystem::path& RootDirectory) = 0;
        virtual bool Save(const ProjectMetadata& Metadata) = 0;
    };
}
