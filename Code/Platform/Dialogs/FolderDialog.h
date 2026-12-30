#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // The system's folder chooser. Built only with the interface, which provides
    // the window system it needs.
    class FolderDialog
    {
    public:
        enum class Status { Idle, Waiting, Chosen, Cancelled, Unavailable };

        // Returns at once. Ignored while a dialog is already open.
        void Show();
        // Reports the outcome once, then returns to Idle.
        Status Poll(std::filesystem::path& Chosen);

    private:
        struct Result;
        std::shared_ptr<Result> Pending;
    };
}
