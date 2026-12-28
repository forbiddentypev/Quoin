#include <PCH/PCH.h>
#include <Core/Application/Application.h>

namespace Quoin
{
    Application::Application()
        : Projects(Events), Context{Events, Services, Configuration}
    {
    }

    Application::~Application()
    {
        try
        {
            Shutdown();
        }
        catch (...)
        {
            // An event handler threw. Member destructors still release everything.
        }
    }

    bool Application::Initialize()
    {
        if (State != ApplicationState::Created)
        {
            return false;
        }

        try
        {
            SetState(ApplicationState::Initializing);
            if (!Services.InitializeAll() || !Plugins.ActivateAll(Context))
            {
                Services.ShutdownAll();
                ExitRequested = false;
                SetState(ApplicationState::Created);
                return false;
            }
            SetState(ApplicationState::Initialized);
        }
        catch (...)
        {
            Plugins.DeactivateAll();
            Services.ShutdownAll();
            ExitRequested = false;
            State = ApplicationState::Created;
            throw;
        }

        // A state-change handler may have shut the application down.
        return State == ApplicationState::Initialized;
    }

    bool Application::Run(const std::function<void(Application&)>& Step)
    {
        if (State != ApplicationState::Initialized || !Step)
        {
            return false;
        }

        try
        {
            SetState(ApplicationState::Running);
            while (!ExitRequested)
            {
                Step(*this);
            }
        }
        catch (...)
        {
            ExitRequested = false;
            State = ApplicationState::Initialized;
            throw;
        }

        ExitRequested = false;
        SetState(ApplicationState::Initialized);
        return true;
    }

    void Application::RequestExit() noexcept
    {
        if (State != ApplicationState::ShuttingDown && State != ApplicationState::Stopped)
        {
            ExitRequested = true;
        }
    }

    void Application::Shutdown()
    {
        if (State == ApplicationState::Initializing || State == ApplicationState::Running)
        {
            RequestExit();
            return;
        }
        if (State == ApplicationState::ShuttingDown || State == ApplicationState::Stopped)
        {
            return;
        }

        // A throwing event handler must not leave teardown half done, so the
        // first exception is held until every step has run.
        std::exception_ptr Failure;
        const auto Attempt = [&Failure](const auto& Action)
        {
            try
            {
                Action();
            }
            catch (...)
            {
                if (!Failure)
                {
                    Failure = std::current_exception();
                }
            }
        };

        Attempt([this] { SetState(ApplicationState::ShuttingDown); });
        Plugins.DeactivateAll();
        Attempt([this] { Projects.Close(); });
        CurrentWorkspace.Close();
        Services.ShutdownAll();
        ExitRequested = false;
        Attempt([this] { SetState(ApplicationState::Stopped); });

        if (Failure)
        {
            std::rethrow_exception(Failure);
        }
    }

    void Application::SetState(ApplicationState NewState)
    {
        const ApplicationStateChangedEvent Changed(State, NewState);
        State = NewState;
        Events.Publish(Changed);
    }
}
