#include <PCH/PCH.h>
#include <Editor/Commands/CommandRegistry.h>

namespace Quoin
{
    void RegisterEditingCommands(CommandRegistry& Registry)
    {
        const auto Add = [&](std::string_view Id, KeyChord Chord, CommandRegistry::Handler Action)
        {
            Registry.Register(std::string(Id), std::move(Action));
            Registry.Bind(Chord, Id);
        };

        struct Motion
        {
            std::string_view Name;
            EditorKey Key;
            bool Control;
            CursorMovement Movement;
        };
        const std::array<Motion, 10> Motions{{
            {"Left", EditorKey::Left, false, CursorMovement::Left},
            {"Right", EditorKey::Right, false, CursorMovement::Right},
            {"WordLeft", EditorKey::Left, true, CursorMovement::WordLeft},
            {"WordRight", EditorKey::Right, true, CursorMovement::WordRight},
            {"Up", EditorKey::Up, false, CursorMovement::Up},
            {"Down", EditorKey::Down, false, CursorMovement::Down},
            {"LineStart", EditorKey::Home, false, CursorMovement::LineStart},
            {"LineEnd", EditorKey::End, false, CursorMovement::LineEnd},
            {"DocumentStart", EditorKey::Home, true, CursorMovement::DocumentStart},
            {"DocumentEnd", EditorKey::End, true, CursorMovement::DocumentEnd},
        }};
        for (const Motion& Entry : Motions)
        {
            const CursorMovement Movement = Entry.Movement;
            Add("Cursor." + std::string(Entry.Name), {Entry.Key, Entry.Control, false},
                [Movement](CommandContext& Context) { Context.Editor.Move(Movement); });
            Add("Select." + std::string(Entry.Name), {Entry.Key, Entry.Control, true},
                [Movement](CommandContext& Context) { Context.Editor.Move(Movement, true); });
        }

        Add("Select.All", {EditorKey::A, true}, [](CommandContext& Context) { Context.Editor.SelectAll(); });
        Add("Edit.Backspace", {EditorKey::Backspace}, [](CommandContext& Context) { Context.Editor.Backspace(); });
        Add("Edit.BackspaceWord", {EditorKey::Backspace, true},
            [](CommandContext& Context) { Context.Editor.Backspace(true); });
        Add("Edit.Delete", {EditorKey::Delete}, [](CommandContext& Context) { Context.Editor.DeleteForward(); });
        Add("Edit.DeleteWord", {EditorKey::Delete, true},
            [](CommandContext& Context) { Context.Editor.DeleteForward(true); });
        Add("Edit.NewLine", {EditorKey::Enter}, [](CommandContext& Context) { Context.Editor.Insert("\n"); });
        Add("Edit.Undo", {EditorKey::Z, true}, [](CommandContext& Context) { Context.Editor.Undo(); });
        Add("Edit.Redo", {EditorKey::Y, true}, [](CommandContext& Context) { Context.Editor.Redo(); });
        Registry.Bind({EditorKey::Z, true, true}, "Edit.Redo");

        Add("Edit.Copy", {EditorKey::C, true}, [](CommandContext& Context)
        {
            if (Context.Editor.HasSelection())
            {
                Context.ClipboardAccess.SetText(Context.Editor.GetSelectedText());
            }
        });
        Add("Edit.Cut", {EditorKey::X, true}, [](CommandContext& Context)
        {
            if (Context.Editor.HasSelection())
            {
                Context.ClipboardAccess.SetText(Context.Editor.GetSelectedText());
                Context.Editor.Backspace();
            }
        });
        Add("Edit.Paste", {EditorKey::V, true}, [](CommandContext& Context)
        {
            const std::string Text = Context.ClipboardAccess.GetText();
            if (!Text.empty())
            {
                // A paste is always its own undo step.
                Context.Editor.BeginGroup();
                Context.Editor.Insert(Text);
                Context.Editor.EndGroup();
            }
        });
    }
}
