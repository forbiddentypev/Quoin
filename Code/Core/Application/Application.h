#pragma once

#include <PCH/PCH.h>
#include <Core/Application/ApplicationState.h>
#include <Core/Configuration/ConfigurationStore.h>
#include <Core/Events/EventBus.h>
#include <Core/Plugins/PluginRegistry.h>
#include <Core/Project/ProjectManager.h>
#include <Core/Services/ServiceRegistry.h>
#include <Core/Workspace/Workspace.h>

namespace Quoin
{
    // Owns the Core subsystems and drives their lifecycle. It has no knowledge of
    // any user interface: the caller supplies the work done on each loop step.
    // Single-threaded. An Application cannot be restarted once stopped.
    class Application
    {
    public:
        Application();
        ~Application();

        Application(const Application&) = delete;
        Application& operator=(const Application&) = delete;

        // Initializes services, then activates plugins. On failure everything is
        // rolled back and the state returns to Created.
        bool Initialize();

        // Calls Step repeatedly until RequestExit, then returns to Initialized.
        // Fails unless Initialized and Step is non-empty.
        bool Run(const std::function<void(Application&)>& Step);
        void RequestExit() noexcept;

        // Deactivates plugins, closes the project and workspace, and shuts down
        // services. During Initialize or Run it only requests exit, so call it
        // again afterwards. Safe to call repeatedly.
        void Shutdown();

        ApplicationState GetState() const noexcept { return State; }
        bool IsExitRequested() const noexcept { return ExitRequested; }

        EventBus& GetEvents() noexcept { return Events; }
        ServiceRegistry& GetServices() noexcept { return Services; }
        ConfigurationStore& GetConfiguration() noexcept { return Configuration; }
        ProjectManager& GetProjects() noexcept { return Projects; }
        Workspace& GetWorkspace() noexcept { return CurrentWorkspace; }
        PluginRegistry& GetPlugins() noexcept { return Plugins; }

    private:
        void SetState(ApplicationState NewState);

        // Declaration order matters: members are destroyed in reverse.
        EventBus Events;
        ConfigurationStore Configuration;
        ServiceRegistry Services;
        ProjectManager Projects;
        Workspace CurrentWorkspace;
        PluginContext Context;
        PluginRegistry Plugins;

        ApplicationState State = ApplicationState::Created;
        bool ExitRequested = false;
    };
}
