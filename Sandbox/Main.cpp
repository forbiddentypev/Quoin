#include <PCH/PCH.h>
#include <Code/Code.h>

#include "Editor/EditorChecks.h"
#include "Workbench/WorkbenchChecks.h"

// Checks of the Core public API; Editor checks live in Editor/. The process exits non-zero if any check fails.
namespace
{
    int FailureCount = 0;

    void Check(bool Condition, std::string_view Description)
    {
        if (!Condition)
        {
            ++FailureCount;
            std::cerr << "FAILED: " << Description << '\n';
        }
    }

    using CallLog = std::vector<std::string>;

    struct NumberEvent : Quoin::Event
    {
        explicit NumberEvent(int InValue) : Value(InValue) {}
        int Value;
    };

    class LoggingService : public Quoin::Service
    {
    public:
        LoggingService(CallLog& InLog, std::string InName, bool InSucceeds = true)
            : Log(InLog), Name(std::move(InName)), Succeeds(InSucceeds)
        {
        }

        bool Initialize() override
        {
            Log.push_back("Initialize " + Name);
            return Succeeds;
        }

        void Shutdown() noexcept override { Log.push_back("Shutdown " + Name); }

    private:
        CallLog& Log;
        std::string Name;
        bool Succeeds;
    };

    // A second service type, since the registry holds one instance per type.
    class OtherService : public LoggingService
    {
    public:
        using LoggingService::LoggingService;
    };

    class LoggingPlugin : public Quoin::Plugin
    {
    public:
        LoggingPlugin(CallLog& InLog, std::string Id, bool InSucceeds = true)
            : Log(InLog), Metadata{Id, Id, "1.0", "Sandbox plugin"}, Succeeds(InSucceeds)
        {
        }

        const Quoin::PluginMetadata& GetMetadata() const noexcept override { return Metadata; }

        bool Activate(Quoin::PluginContext& Context) override
        {
            Log.push_back("Activate " + Metadata.Id);
            Context.Configuration.Set(Metadata.Id + ".Active", "true");
            return Succeeds;
        }

        void Deactivate() noexcept override { Log.push_back("Deactivate " + Metadata.Id); }

    private:
        CallLog& Log;
        Quoin::PluginMetadata Metadata;
        bool Succeeds;
    };

    class MemoryProjectStorage : public Quoin::ProjectStorage
    {
    public:
        std::optional<Quoin::ProjectMetadata> Load(const std::filesystem::path& RootDirectory) override
        {
            if (Stored && Stored->RootDirectory == RootDirectory)
            {
                return Stored;
            }
            return std::nullopt;
        }

        bool Save(const Quoin::ProjectMetadata& Metadata) override
        {
            Stored = Metadata;
            return true;
        }

    private:
        std::optional<Quoin::ProjectMetadata> Stored;
    };

    void CheckEvents()
    {
        Quoin::EventBus Bus;
        std::vector<int> Received;
        Quoin::Subscription Second;
        Quoin::Subscription Late;

        Quoin::Subscription First = Bus.Subscribe<NumberEvent>([&](const NumberEvent& Published)
        {
            Received.push_back(Published.Value);
            Second.Reset();
            if (!Late.IsActive())
            {
                Late = Bus.Subscribe<NumberEvent>([&](const NumberEvent& Next) { Received.push_back(Next.Value * 100); });
            }
        });
        Second = Bus.Subscribe<NumberEvent>([&](const NumberEvent&) { Received.push_back(-1); });

        const NumberEvent One(1);
        Bus.Publish(static_cast<const Quoin::Event&>(One));
        Check(Received == std::vector<int>{1}, "cancelled and newly added handlers skip the current publish");

        Bus.Publish(NumberEvent(2));
        Check(Received == std::vector<int>{1, 2, 200}, "a handler added earlier receives the next publish");

        First.Reset();
        Late.Reset();
        Check(Bus.GetSubscriberCount(typeid(NumberEvent)) == 0, "reset removes subscriptions");

        {
            const Quoin::Subscription Scoped = Bus.Subscribe<NumberEvent>([](const NumberEvent&) {});
            Check(Bus.GetSubscriberCount(typeid(NumberEvent)) == 1, "subscription registers a handler");
        }
        Check(Bus.GetSubscriberCount(typeid(NumberEvent)) == 0, "leaving scope unsubscribes");
        Check(!Bus.Subscribe<NumberEvent>({}).IsActive(), "empty handler is rejected");

        auto Temporary = std::make_unique<Quoin::EventBus>();
        int Calls = 0;
        Quoin::Subscription Destroyer = Temporary->Subscribe<NumberEvent>([&](const NumberEvent&) { Temporary.reset(); });
        Quoin::Subscription Skipped = Temporary->Subscribe<NumberEvent>([&](const NumberEvent&) { ++Calls; });
        Temporary->Publish(NumberEvent(3));
        Check(Calls == 0 && !Destroyer.IsActive() && !Skipped.IsActive(), "bus may be destroyed by a handler");
    }

    void CheckServices()
    {
        CallLog Log;
        {
            Quoin::ServiceRegistry Services;
            auto First = std::make_shared<LoggingService>(Log, "A");
            Check(Services.Register(First), "service registers");
            Check(!Services.Register(First), "duplicate service type is rejected");
            Check(!Services.Register(std::shared_ptr<OtherService>()), "null service is rejected");
            Check(Services.Register(std::make_shared<OtherService>(Log, "B")), "second type registers");
            Check(Services.Find<LoggingService>() == First, "service is found by type");
            Check(Services.InitializeAll() && Services.IsInitialized(), "services initialize");
        }
        Check(Log == CallLog{"Initialize A", "Initialize B", "Shutdown B", "Shutdown A"},
              "services shut down in reverse order");

        Log.clear();
        Quoin::ServiceRegistry Failing;
        Failing.Register(std::make_shared<LoggingService>(Log, "A"));
        Failing.Register(std::make_shared<OtherService>(Log, "B", false));
        Check(!Failing.InitializeAll(), "a failing service aborts initialization");
        Check(Log == CallLog{"Initialize A", "Initialize B", "Shutdown A"}, "initialized services roll back");
        Failing.Clear();
        Check(Failing.GetCount() == 0 && !Failing.Find<LoggingService>(), "clear releases services");
    }

    void CheckConfiguration()
    {
        Quoin::ConfigurationStore Store;
        Check(Store.Set("Editor.Font", "Mono = 12 # not a comment"), "valid entry is stored");
        Check(Store.Set("Empty", ""), "empty value is stored");
        Check(!Store.Set("", "x") && !Store.Set("A=B", "x") && !Store.Set("#A", "x") && !Store.Set("A", "x\ny"),
              "invalid entries are rejected");
        Check(Store.GetOr("Missing", "Default") == "Default", "fallback is returned");

        const auto Unique = std::chrono::steady_clock::now().time_since_epoch().count();
        const std::filesystem::path File =
            std::filesystem::temp_directory_path() / ("QuoinSandbox" + std::to_string(Unique) + ".config");
        const Quoin::FileConfigurationStorage Storage(File);

        Quoin::ConfigurationStore Loaded;
        Check(!Storage.Load(Loaded), "loading a missing file fails");
        Check(Storage.Save(Store) && Storage.Save(Store), "configuration saves and overwrites");
        Check(Storage.Load(Loaded) && Loaded.GetAll() == Store.GetAll(), "configuration round-trips");

        std::ofstream(File, std::ios::trunc) << "Good=1\nmalformed\n";
        Check(!Storage.Load(Loaded) && Loaded.GetAll() == Store.GetAll(), "failed load keeps the old contents");

        std::ofstream(File, std::ios::trunc) << "\xEF\xBB\xBF# Comment\r\n\r\nKey=Value\r\n";
        Check(Storage.Load(Loaded) && Loaded.GetAll().size() == 1 && Loaded.GetOr("Key", "") == "Value",
              "byte order mark, comments and CRLF are handled");

        Check(Loaded.Remove("Key") && !Loaded.Contains("Key"), "entry is removed");
        std::error_code Error;
        std::filesystem::remove(File, Error);
    }

    void CheckProjectAndWorkspace()
    {
        Quoin::EventBus Bus;
        Quoin::ProjectManager Projects(Bus);
        MemoryProjectStorage Storage;
        int Opened = 0;
        int Closed = 0;
        const auto OnOpened = Bus.Subscribe<Quoin::ProjectOpenedEvent>([&](const Quoin::ProjectOpenedEvent&) { ++Opened; });
        const auto OnClosed = Bus.Subscribe<Quoin::ProjectClosedEvent>([&](const Quoin::ProjectClosedEvent&) { ++Closed; });

        Check(!Projects.Create({"", "Demo"}) && !Projects.Create({"Demo", ""}), "incomplete metadata is rejected");
        Check(!Projects.Load("Demo", Storage), "loading an unknown project fails");
        Check(Projects.Create({"Demo", "Demo"}), "project is created");
        Check(!Projects.Create({"Other", "Other"}), "only one project is open");
        Check(Projects.GetActive()->GetState() == Quoin::ProjectState::Unsaved, "new project is unsaved");
        Check(Projects.Save(Storage) && Projects.GetActive()->GetState() == Quoin::ProjectState::Saved, "project saves");
        Check(Projects.Close() && !Projects.GetActive() && !Projects.Close(), "project closes once");
        Check(Projects.Load("Demo", Storage) && Projects.GetActive()->GetMetadata().Name == "Demo", "project loads");
        Check(Opened == 2 && Closed == 1, "project events are published");

        Quoin::Workspace Space;
        Check(!Space.AddProject("Demo"), "a closed workspace rejects projects");
        Check(Space.Open("Main") && !Space.Open("Again") && !Space.GetName().empty(), "workspace opens once");
        Check(Space.AddProject("Root/Demo") && !Space.AddProject("Root/./Demo/"), "equivalent paths are one project");
        Check(Space.RemoveProject("Root/Demo/") && Space.GetProjects().empty(), "project is removed");
        Space.Close();
        Check(Space.GetState() == Quoin::WorkspaceState::Closed, "workspace closes");
    }

    void CheckApplication()
    {
        CallLog Log;
        {
            Quoin::Application App;
            std::vector<Quoin::ApplicationState> States;
            const auto OnState = App.GetEvents().Subscribe<Quoin::ApplicationStateChangedEvent>(
                [&](const Quoin::ApplicationStateChangedEvent& Changed) { States.push_back(Changed.Current); });

            Check(App.GetServices().Register(std::make_shared<LoggingService>(Log, "S")), "application takes services");
            Check(App.GetPlugins().Register(std::make_unique<LoggingPlugin>(Log, "P")), "plugin registers");
            Check(!App.GetPlugins().Register(std::make_unique<LoggingPlugin>(Log, "P")), "duplicate plugin is rejected");
            Check(!App.GetPlugins().Register(std::make_unique<LoggingPlugin>(Log, "")), "empty plugin id is rejected");
            Check(App.GetPlugins().Find("P") != nullptr, "plugin is found");

            int Steps = 0;
            const auto Step = [&](Quoin::Application& Running)
            {
                if (++Steps == 3)
                {
                    Running.RequestExit();
                }
            };
            Check(!App.Run(Step), "run requires initialization");
            Check(App.Initialize() && !App.Initialize(), "application initializes once");
            Check(!App.GetServices().Register(std::make_shared<OtherService>(Log, "Late")), "late service is rejected");
            Check(App.Run(Step) && Steps == 3, "run loops until exit is requested");
            Check(App.GetState() == Quoin::ApplicationState::Initialized, "run returns to initialized");

            using Seen = Quoin::ApplicationState;
            Check(States == std::vector<Seen>{Seen::Initializing, Seen::Initialized, Seen::Running, Seen::Initialized},
                  "state changes are published in order");
            States.clear();
            Check(App.Run([](Quoin::Application& Running) { Running.Shutdown(); }) &&
                  App.GetState() == Quoin::ApplicationState::Initialized, "shutdown during run only requests exit");
            Check(States == std::vector<Quoin::ApplicationState>{Quoin::ApplicationState::Running,
                                                                 Quoin::ApplicationState::Initialized},
                  "a second run is allowed");
            States.clear();

            App.GetWorkspace().Open("Main");
            App.GetProjects().Create({"Demo", "Demo"});
            App.Shutdown();
            App.Shutdown();
            Check(App.GetState() == Quoin::ApplicationState::Stopped && !App.Initialize(), "application stops for good");
            Check(!App.GetProjects().GetActive() &&
                  App.GetWorkspace().GetState() == Quoin::WorkspaceState::Closed, "shutdown closes project and workspace");

            using State = Quoin::ApplicationState;
            Check(States == std::vector<State>{State::ShuttingDown, State::Stopped},
                  "shutdown publishes its state changes");
        }
        Check(Log == CallLog{"Initialize S", "Activate P", "Deactivate P", "Shutdown S"},
              "lifecycle order is services, plugins, then reverse");

        Log.clear();
        {
            Quoin::Application App;
            App.GetServices().Register(std::make_shared<LoggingService>(Log, "S"));
            App.GetPlugins().Register(std::make_unique<LoggingPlugin>(Log, "A"));
            App.GetPlugins().Register(std::make_unique<LoggingPlugin>(Log, "B", false));
            Check(!App.Initialize() && App.GetState() == Quoin::ApplicationState::Created,
                  "a failing plugin aborts initialization");
        }
        Check(Log == CallLog{"Initialize S", "Activate A", "Activate B", "Deactivate A", "Shutdown S"},
              "plugin failure rolls everything back");

        Log.clear();
        {
            Quoin::Application App;
            App.GetServices().Register(std::make_shared<LoggingService>(Log, "S"));
            App.Initialize();
            App.GetProjects().Create({"Demo", "Demo"});
            const auto OnClosed = App.GetEvents().Subscribe<Quoin::ProjectClosedEvent>(
                [](const Quoin::ProjectClosedEvent&) { throw std::runtime_error("handler failure"); });

            bool Threw = false;
            try
            {
                App.Shutdown();
            }
            catch (const std::runtime_error&)
            {
                Threw = true;
            }
            Check(Threw && App.GetState() == Quoin::ApplicationState::Stopped &&
                  Log == CallLog{"Initialize S", "Shutdown S"}, "shutdown completes despite a throwing handler");
        }
    }
}

int main(int ArgumentCount, char** Arguments)
{
    if (ArgumentCount > 1)
    {
        if (std::string_view(Arguments[1]) != "--Editor" || ArgumentCount > 3)
        {
            std::cerr << "Usage: Sandbox [--Editor [path]]\n";
            return 2;
        }
#ifdef QuoinHasInterface
        Quoin::Application App;
        return Quoin::RunEditor(App, ArgumentCount == 3 ? Arguments[2] : "") ? 0 : 1;
#else
        std::cerr << "Built without the editor window. Configure with -DQuoinBuildInterface=ON.\n";
        return 2;
#endif
    }

    CheckEvents();
    CheckServices();
    CheckConfiguration();
    CheckProjectAndWorkspace();
    CheckApplication();
    FailureCount += RunEditorChecks();
    FailureCount += RunWorkbenchChecks();

    if (FailureCount != 0)
    {
        std::cerr << FailureCount << " check(s) failed\n";
        return 1;
    }
    std::cout << "All checks passed\n";
    return 0;
}
