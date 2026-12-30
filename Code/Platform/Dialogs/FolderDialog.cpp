#include <PCH/PCH.h>
#include <Platform/Dialogs/FolderDialog.h>

#include <SDL3/SDL.h>

namespace Quoin
{
    // The callback may run on another thread and may outlive the dialog object.
    struct FolderDialog::Result
    {
        SDL_Mutex* Lock = SDL_CreateMutex();
        Status State = Status::Waiting;
        std::string Path;

        ~Result() { SDL_DestroyMutex(Lock); }
    };

    void FolderDialog::Show()
    {
        if (Pending)
        {
            return;
        }
        Pending = std::make_shared<Result>();
        const auto Done = [](void* Data, const char* const* Files, int)
        {
            const std::unique_ptr<std::shared_ptr<Result>> Holder(static_cast<std::shared_ptr<Result>*>(Data));
            Result& Outcome = **Holder;
            SDL_LockMutex(Outcome.Lock);
            Outcome.State = !Files ? Status::Unavailable : !*Files ? Status::Cancelled : Status::Chosen;
            if (Files && *Files)
            {
                Outcome.Path = *Files;
            }
            SDL_UnlockMutex(Outcome.Lock);
        };
        SDL_ShowOpenFolderDialog(Done, new std::shared_ptr<Result>(Pending), nullptr, nullptr, false);
    }

    FolderDialog::Status FolderDialog::Poll(std::filesystem::path& Chosen)
    {
        if (!Pending)
        {
            return Status::Idle;
        }
        SDL_LockMutex(Pending->Lock);
        const Status State = Pending->State;
        if (State == Status::Chosen)
        {
            Chosen = Pending->Path;
        }
        SDL_UnlockMutex(Pending->Lock);
        if (State != Status::Waiting)
        {
            Pending.reset();
        }
        return State;
    }
}
