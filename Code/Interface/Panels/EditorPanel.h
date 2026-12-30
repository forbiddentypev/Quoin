#pragma once

#include <PCH/PCH.h>

#include <Editor/Editor.h>

namespace Quoin
{
    // Draws one document and passes input to the Editor system. Holds view state
    // only. Call Draw inside a UI frame. Every argument of the constructor must
    // outlive the panel.
    class EditorPanel
    {
    public:
        EditorPanel(DocumentManager& InDocuments, const DiagnosticStore& InDiagnostics,
                    const SyntaxHighlighter& InHighlighter, EditorSettings InSettings, DocumentId InCurrent);

        EditorPanel(const EditorPanel&) = delete;
        EditorPanel& operator=(const EditorPanel&) = delete;

        void Draw(bool CloseRequested);

        bool WantsExit() const noexcept { return Exit; }
        DocumentId GetCurrent() const noexcept { return Current; }

    private:
        enum class Action { None, New, Open, Exit };
        enum class Prompt { None, Find, GoToLine, Open, SaveAs, Confirm };

        void RegisterCommands();
        void HandleKeys(Document& Target, bool TextFocused);
        void DrawMenu(Document& Target);
        void DrawBar(Document& Target);
        void DrawText(Document& Target);
        void DrawStatus(const Document& Target) const;

        // Runs an action, first asking about unsaved changes.
        void Request(Action Wanted);
        void Perform(Action Wanted);
        bool Save();
        void Show(Prompt Wanted);
        void Switch(DocumentId Next);

        DocumentManager& Documents;
        const DiagnosticStore& Diagnostics;
        const SyntaxHighlighter& Highlighter;
        EditorSettings Settings;
        CommandRegistry Commands;
        std::unique_ptr<Clipboard> SystemClipboard;

        DocumentId Current;
        Action Pending = Action::None;
        Prompt Active = Prompt::None;
        std::array<char, 1024> Input{};
        std::array<char, 256> Query{};
        std::array<char, 256> Replacement{};
        std::string Message;
        TextPosition SeenCursor;
        std::size_t SeenRevision = 0;
        float ContentWidth = 0.0f;
        bool CaseSensitive = false;
        bool FocusText = true;
        bool FocusInput = false;
        bool Reveal = true;
        bool Dragging = false;
        // Set when a text field closes, so its Enter does not also reach the text.
        bool SkipKeys = false;
        bool Exit = false;
    };
}
