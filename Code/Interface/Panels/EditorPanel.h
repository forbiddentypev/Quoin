#pragma once

#include <PCH/PCH.h>
#include <Interface/Window/Theme.h>

#include <Editor/Editor.h>
#include <Language/Language.h>

namespace Quoin
{
    // Per-document view state.
    struct EditorViewState
    {
        const LanguageSupport* Language = nullptr;
        HighlightCache Highlighting;
        TextPosition SeenCursor;
        std::size_t SeenRevision = 0;
        float ContentWidth = 0.0f;
        bool Reveal = true;
    };

    // Draws a document's text, with find and completion, and passes input to the
    // Editor system.
    class EditorPanel
    {
    public:
        EditorPanel();

        EditorPanel(const EditorPanel&) = delete;
        EditorPanel& operator=(const EditorPanel&) = delete;

        // Fills the current UI region. AcceptInput is false while a dialog is open.
        void Draw(Document& Target, EditorViewState& View, const DiagnosticStore& Diagnostics,
                  const EditorSettings& Settings, const Fonts& Faces, bool AcceptInput);

        void Focus() noexcept { FocusText = true; }
        void ShowFind() noexcept;
        void RequestCompletion() noexcept { WantsCompletion = true; }
        // Runs an editing command, for menus and toolbar buttons.
        void Execute(std::string_view Command, Document& Target);

    private:
        void DrawFind(Document& Target, EditorViewState& View);
        void HandleKeys(Document& Target, EditorViewState& View, const EditorSettings& Settings);
        bool HandleCompletionKeys(Document& Target);
        void UpdateCompletion(Document& Target, EditorViewState& View);

        CommandRegistry Commands;
        std::unique_ptr<Clipboard> SystemClipboard;
        std::unique_ptr<CompletionSession> Completion;
        std::array<char, 256> Query{};
        std::array<char, 256> Replacement{};
        bool CaseSensitive = false;
        bool Finding = false;
        bool FocusFind = false;
        bool FocusText = true;
        bool Dragging = false;
        bool SkipKeys = false;
        bool WantsCompletion = false;
    };
}
