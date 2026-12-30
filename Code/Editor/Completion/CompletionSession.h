#pragma once

#include <PCH/PCH.h>
#include <Editor/TextEditor/TextEditor.h>

namespace Quoin
{
    struct CompletionItem
    {
        std::string Label;
        std::string InsertText;
        std::string Detail;
    };

    class CompletionProvider
    {
    public:
        virtual ~CompletionProvider() = default;

        virtual std::vector<CompletionItem> Complete(const TextBuffer& Buffer, TextPosition Position) = 0;
    };

    // One completion request at a time, over every registered provider.
    class CompletionSession
    {
    public:
        void AddProvider(std::shared_ptr<CompletionProvider> Provider);

        // Returns true if there is at least one item.
        bool Request(const TextEditor& Editor);
        void Cancel() noexcept;

        const std::vector<CompletionItem>& GetItems() const noexcept { return Items; }
        std::size_t GetSelected() const noexcept { return Selected; }
        bool Select(std::size_t Index) noexcept;

        // Replaces the word before the cursor with the selected item. Fails if
        // the text or cursor changed since the request.
        bool Apply(TextEditor& Editor);

    private:
        std::vector<std::shared_ptr<CompletionProvider>> Providers;
        std::vector<CompletionItem> Items;
        std::size_t Selected = 0;
        std::size_t Revision = 0;
        TextPosition Position;
        const TextEditor* Source = nullptr;
    };
}
