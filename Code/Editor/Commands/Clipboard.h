#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    class Clipboard
    {
    public:
        virtual ~Clipboard() = default;

        virtual std::string GetText() = 0;
        virtual void SetText(std::string_view Text) = 0;
    };

    // Process-local clipboard, for use without a window.
    class MemoryClipboard : public Clipboard
    {
    public:
        std::string GetText() override { return Contents; }
        void SetText(std::string_view Text) override { Contents = Text; }

    private:
        std::string Contents;
    };
}
