#pragma once

#include <PCH/PCH.h>
#include <Editor/Commands/Clipboard.h>
#include <Editor/TextEditor/TextEditor.h>

namespace Quoin
{
    // Keys that can take part in a shortcut, independent of any UI library.
    enum class EditorKey
    {
        A, B, C, F, G, H, N, O, S, V, W, X, Y, Z,
        Space, F5,
        Left, Right, Up, Down,
        Home, End,
        Backspace, Delete, Enter, Tab
    };

    struct KeyChord
    {
        EditorKey Key;
        bool Control = false;
        bool Shift = false;

        auto operator<=>(const KeyChord&) const = default;
    };

    struct CommandContext
    {
        TextEditor& Editor;
        Clipboard& ClipboardAccess;
    };

    class CommandRegistry
    {
    public:
        using Handler = std::function<void(CommandContext&)>;

        // Fails on an empty or duplicate id, or an empty handler.
        bool Register(std::string Id, Handler Action);
        bool Execute(std::string_view Id, CommandContext& Context) const;

        // Fails if the command is unknown. Rebinding a chord replaces it.
        bool Bind(KeyChord Chord, std::string_view Id);
        // Empty if nothing is bound.
        std::string_view FindBinding(KeyChord Chord) const noexcept;

    private:
        std::map<std::string, Handler, std::less<>> Commands;
        std::map<KeyChord, std::string> Bindings;
    };

    // Movement, selection, deletion, clipboard and history commands with the
    // usual key bindings.
    void RegisterEditingCommands(CommandRegistry& Registry);
}
