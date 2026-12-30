#include <PCH/PCH.h>
#include <Interface/Window/EditorWindow.h>

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

namespace Quoin
{
    struct EditorWindowState
    {
        SDL_Window* Window = nullptr;
        SDL_Renderer* Renderer = nullptr;
        ImGuiContext* Context = nullptr;
        bool PlatformReady = false;
        bool RendererReady = false;
        // Frames still to draw before waiting for input again.
        int PendingFrames = 3;
    };

    namespace
    {
        constexpr float FontSize = 16.0f;

        std::filesystem::path FindFont(const std::filesystem::path& Requested)
        {
            const std::array<std::filesystem::path, 5> Candidates{
                Requested,
                "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
                "/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono.ttf",
                "C:/Windows/Fonts/consola.ttf",
                "/System/Library/Fonts/Menlo.ttc"};
            std::error_code Error;
            for (const std::filesystem::path& Candidate : Candidates)
            {
                if (!Candidate.empty() && std::filesystem::is_regular_file(Candidate, Error))
                {
                    return Candidate;
                }
            }
            return {};
        }
    }

    EditorWindow::EditorWindow() = default;

    EditorWindow::~EditorWindow()
    {
        Close();
    }

    bool EditorWindow::Open(const std::string& Title, int Width, int Height, const std::filesystem::path& FontPath)
    {
        Close();
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            Error = SDL_GetError();
            return false;
        }
        State = std::make_unique<EditorWindowState>();

        if (!SDL_CreateWindowAndRenderer(Title.c_str(), Width, Height,
                                         SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                         &State->Window, &State->Renderer))
        {
            Error = SDL_GetError();
            Close();
            return false;
        }
        SDL_SetRenderVSync(State->Renderer, 1);

        State->Context = ImGui::CreateContext();
        ImGuiIO& Io = ImGui::GetIO();
        Io.IniFilename = nullptr;
        const std::filesystem::path Font = FindFont(FontPath);
        if (Font.empty() || !Io.Fonts->AddFontFromFileTTF(Font.string().c_str(), FontSize))
        {
            Io.Fonts->AddFontDefault();
        }

        State->PlatformReady = ImGui_ImplSDL3_InitForSDLRenderer(State->Window, State->Renderer);
        State->RendererReady = State->PlatformReady && ImGui_ImplSDLRenderer3_Init(State->Renderer);
        if (!State->RendererReady)
        {
            Error = "Dear ImGui backend initialization failed";
            Close();
            return false;
        }
        return true;
    }

    void EditorWindow::Close() noexcept
    {
        if (!State)
        {
            return;
        }
        if (State->RendererReady)
        {
            ImGui_ImplSDLRenderer3_Shutdown();
        }
        if (State->PlatformReady)
        {
            ImGui_ImplSDL3_Shutdown();
        }
        if (State->Context)
        {
            ImGui::DestroyContext(State->Context);
        }
        SDL_DestroyRenderer(State->Renderer);
        SDL_DestroyWindow(State->Window);
        SDL_Quit();
        State.reset();
    }

    void EditorWindow::Frame(const std::function<void(bool)>& Draw)
    {
        if (!State)
        {
            return;
        }
        if (State->PendingFrames == 0)
        {
            SDL_WaitEventTimeout(nullptr, 250);
        }

        bool CloseRequested = false;
        SDL_Event Event;
        while (SDL_PollEvent(&Event))
        {
            ImGui_ImplSDL3_ProcessEvent(&Event);
            CloseRequested = CloseRequested || Event.type == SDL_EVENT_QUIT ||
                             Event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED;
            State->PendingFrames = 3;
        }
        if (State->PendingFrames > 0)
        {
            --State->PendingFrames;
        }
        // The editor draws its own text area, so text input stays on.
        if (!SDL_TextInputActive(State->Window))
        {
            SDL_StartTextInput(State->Window);
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        Draw(CloseRequested);
        ImGui::Render();

        const ImGuiIO& Io = ImGui::GetIO();
        SDL_SetRenderScale(State->Renderer, Io.DisplayFramebufferScale.x, Io.DisplayFramebufferScale.y);
        SDL_SetRenderDrawColor(State->Renderer, 24, 24, 24, 255);
        SDL_RenderClear(State->Renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), State->Renderer);
        SDL_RenderPresent(State->Renderer);
    }

    void EditorWindow::SetTitle(const std::string& Title)
    {
        if (State && Title != SDL_GetWindowTitle(State->Window))
        {
            SDL_SetWindowTitle(State->Window, Title.c_str());
        }
    }
}
