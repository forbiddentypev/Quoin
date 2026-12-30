#include <PCH/PCH.h>
#include <Interface/Window/EditorWindow.h>

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h>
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
        float DragLeft = 0.0f;
        float DragRight = 0.0f;
        float DragHeight = 0.0f;
    };

    namespace
    {
        constexpr int ResizeMargin = 6;

        // Restores what the missing system title bar provided: moving and resizing.
        SDL_HitTestResult SDLCALL HitTest(SDL_Window* Window, const SDL_Point* Point, void* Data)
        {
            const auto& State = *static_cast<const EditorWindowState*>(Data);
            int Width = 0;
            int Height = 0;
            SDL_GetWindowSize(Window, &Width, &Height);
            if (!(SDL_GetWindowFlags(Window) & SDL_WINDOW_MAXIMIZED))
            {
                const bool Left = Point->x < ResizeMargin;
                const bool Right = Point->x >= Width - ResizeMargin;
                const bool Top = Point->y < ResizeMargin;
                const bool Bottom = Point->y >= Height - ResizeMargin;
                if (Top)
                {
                    return Left ? SDL_HITTEST_RESIZE_TOPLEFT
                                : Right ? SDL_HITTEST_RESIZE_TOPRIGHT : SDL_HITTEST_RESIZE_TOP;
                }
                if (Bottom)
                {
                    return Left ? SDL_HITTEST_RESIZE_BOTTOMLEFT
                                : Right ? SDL_HITTEST_RESIZE_BOTTOMRIGHT : SDL_HITTEST_RESIZE_BOTTOM;
                }
                if (Left || Right)
                {
                    return Left ? SDL_HITTEST_RESIZE_LEFT : SDL_HITTEST_RESIZE_RIGHT;
                }
            }
            const auto X = static_cast<float>(Point->x);
            const bool Drag = static_cast<float>(Point->y) < State.DragHeight && X >= State.DragLeft &&
                              X < State.DragRight;
            return Drag ? SDL_HITTEST_DRAGGABLE : SDL_HITTEST_NORMAL;
        }

        bool IsModifier(SDL_Keycode Key)
        {
            return Key == SDLK_LCTRL || Key == SDLK_RCTRL || Key == SDLK_LSHIFT || Key == SDLK_RSHIFT ||
                   Key == SDLK_LALT || Key == SDLK_RALT || Key == SDLK_LGUI || Key == SDLK_RGUI;
        }

        std::filesystem::path FindFontDirectory()
        {
            std::error_code Error;
            if (const char* Base = SDL_GetBasePath())
            {
                const std::filesystem::path Beside = std::filesystem::path(Base) / "Assets" / "Fonts";
                if (std::filesystem::is_directory(Beside, Error))
                {
                    return Beside;
                }
            }
            return QuoinFontDirectory;
        }
    }

    EditorWindow::EditorWindow() = default;

    EditorWindow::~EditorWindow()
    {
        Close();
    }

    bool EditorWindow::Open(const std::string& Title, const std::filesystem::path& CodeFont)
    {
        Close();
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            Error = SDL_GetError();
            return false;
        }
        State = std::make_unique<EditorWindowState>();

        int Width = 1600;
        int Height = 900;
        SDL_Rect Usable{};
        if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &Usable))
        {
            Width = std::min(Width, Usable.w);
            Height = std::min(Height, Usable.h);
        }
        if (!SDL_CreateWindowAndRenderer(Title.c_str(), Width, Height,
                                         SDL_WINDOW_BORDERLESS | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                         &State->Window, &State->Renderer))
        {
            Error = SDL_GetError();
            Close();
            return false;
        }
        SDL_SetWindowPosition(State->Window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        SDL_SetWindowMinimumSize(State->Window, std::min(Width, 900), std::min(Height, 560));
        SDL_SetWindowHitTest(State->Window, HitTest, State.get());
        SDL_SetRenderVSync(State->Renderer, 1);

        State->Context = ImGui::CreateContext();
        ImGuiIO& Io = ImGui::GetIO();
        // The layout starts from its defaults on every launch.
        Io.IniFilename = nullptr;
        Io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        LoadedFonts = LoadFonts(FindFontDirectory(), CodeFont);
        ApplyTheme();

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
        // The UI library may take several frames to apply fast input, so there is
        // no waiting while any of it is still queued.
        if (State->PendingFrames == 0 && ImGui::GetCurrentContext()->InputEventsQueue.empty())
        {
            SDL_WaitEventTimeout(nullptr, 250);
        }

        bool CloseRequested = false;
        bool KeyPressed = false;
        SDL_Event Event;
        while (SDL_PeepEvents(&Event, 1, SDL_PEEKEVENT, SDL_EVENT_FIRST, SDL_EVENT_LAST) > 0 ||
               (SDL_PumpEvents(), SDL_PeepEvents(&Event, 1, SDL_PEEKEVENT, SDL_EVENT_FIRST, SDL_EVENT_LAST) > 0))
        {
            // A shortcut's modifier must stay down until its key has been acted
            // on, or a quick press in a slow frame reads as the key alone.
            if (Event.type == SDL_EVENT_KEY_UP && IsModifier(Event.key.key) &&
                (KeyPressed || !ImGui::GetCurrentContext()->InputEventsQueue.empty()))
            {
                State->PendingFrames = std::max(State->PendingFrames, 2);
                break;
            }
            if (!SDL_PollEvent(&Event))
            {
                break;
            }
            KeyPressed = KeyPressed || (Event.type == SDL_EVENT_KEY_DOWN && !IsModifier(Event.key.key));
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
        SDL_SetRenderDrawColor(State->Renderer, 15, 13, 28, 255);
        SDL_RenderClear(State->Renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), State->Renderer);
        SDL_RenderPresent(State->Renderer);
    }

    void EditorWindow::Minimize()
    {
        if (State)
        {
            SDL_MinimizeWindow(State->Window);
        }
    }

    bool EditorWindow::IsMaximized() const
    {
        return State && (SDL_GetWindowFlags(State->Window) & SDL_WINDOW_MAXIMIZED) != 0;
    }

    void EditorWindow::ToggleMaximize()
    {
        if (!State)
        {
            return;
        }
        if (IsMaximized())
        {
            SDL_RestoreWindow(State->Window);
        }
        else
        {
            SDL_MaximizeWindow(State->Window);
        }
    }

    void EditorWindow::SetDragArea(float Left, float Right, float Height)
    {
        if (State)
        {
            State->DragLeft = Left;
            State->DragRight = Right;
            State->DragHeight = Height;
        }
    }

    void EditorWindow::SetTitle(const std::string& Title)
    {
        if (State && Title != SDL_GetWindowTitle(State->Window))
        {
            SDL_SetWindowTitle(State->Window, Title.c_str());
        }
    }
}
