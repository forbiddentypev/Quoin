#include <PCH/PCH.h>
#include <Code/Code.h>

#include "EditorChecks.h"

namespace
{
    int FailureCount = 0;

    void Check(bool Condition, std::string_view Description)
    {
        if (!Condition)
        {
            ++FailureCount;
            std::cerr << "FAILED: " << Description << '\n';
        }
    }

    std::string Text(const Quoin::TextEditor& Editor) { return Editor.GetBuffer().GetText(); }

    using Move = Quoin::CursorMovement;

    void CheckEditing()
    {
        Quoin::TextEditor Editor;
        Editor.Backspace();
        Editor.DeleteForward();
        Editor.Move(Move::Left);
        Editor.Move(Move::Up);
        Editor.Move(Move::Down);
        Check(Text(Editor).empty() && !Editor.CanUndo(), "edits at buffer boundaries do nothing");

        for (const char* Character : {"o", "n", "e", " ", "t", "w", "o"})
        {
            Editor.Insert(Character);
        }
        Check(Editor.Undo() && Text(Editor) == "one", "typing undoes by word");
        Check(Editor.Undo() && Text(Editor).empty() && !Editor.Undo(), "first word undoes");
        Check(Editor.Redo() && Editor.Redo() && !Editor.Redo() && Text(Editor) == "one two", "redo restores");

        Editor.Select({{0, 0}, {0, 3}});
        Check(Editor.GetSelectedText() == "one", "selection text");
        Editor.Insert("1\r\nx\ry");
        Check(Text(Editor) == "1\nx\ny two", "selection is replaced and breaks are normalized");
        Check(Editor.Undo() && Text(Editor) == "one two" && Editor.GetSelectedText() == "one",
              "undo restores the selection");
        Editor.Insert("z");
        Check(!Editor.CanRedo(), "a new edit discards redo");

        Editor.Reset("ab\ncd");
        Editor.SetCursor({1, 0});
        Editor.Backspace();
        Check(Text(Editor) == "abcd" && Editor.GetCursor() == Quoin::TextPosition{0, 2}, "backspace joins lines");
        Editor.DeleteForward();
        Check(Text(Editor) == "abd", "delete forward");
        Editor.SetCursor({9, 9});
        Check(Editor.GetCursor() == Editor.GetBuffer().GetEnd(), "cursor is clamped");

        Editor.Reset("alpha  beta.gamma");
        Editor.Move(Move::WordRight);
        Check(Editor.GetCursor().Column == 5, "word right");
        Editor.Move(Move::WordRight);
        Check(Editor.GetCursor().Column == 11, "word right skips spaces");
        Editor.Move(Move::WordLeft, true);
        Check(Editor.GetSelectedText() == "beta", "word left selects");
        Editor.Backspace(true);
        Check(Text(Editor) == "alpha  .gamma", "selection wins over word delete");

        Editor.Reset("long line\nab\nlonger one");
        Editor.SetCursor({0, 7});
        Editor.Move(Move::Down);
        Editor.Move(Move::Down);
        Check(Editor.GetCursor() == Quoin::TextPosition{2, 7}, "vertical movement keeps the column");
    }

    void CheckUtf8()
    {
        Quoin::TextEditor Editor;
        // a, e acute, euro sign, an emoji, b
        const std::string Sample = "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80" "b";
        Editor.Reset(Sample);
        std::vector<std::size_t> Stops;
        for (int Step = 0; Step < 5; ++Step)
        {
            Editor.Move(Move::Right);
            Stops.push_back(Editor.GetCursor().Column);
        }
        Check(Stops == std::vector<std::size_t>{1, 3, 6, 10, 11}, "cursor steps over whole characters");
        Editor.SetCursor({0, 8});
        Check(Editor.GetCursor().Column == 6, "cursor snaps out of a character");
        Editor.Move(Move::Right);
        Editor.Backspace();
        Check(Text(Editor) == "a\xC3\xA9\xE2\x82\xAC" "b", "backspace removes a whole character");

        Editor.Reset("\x80\xC3");
        Editor.Move(Move::Right);
        Check(Editor.GetCursor().Column == 1, "malformed bytes are single characters");
    }

    void CheckCommands()
    {
        Quoin::CommandRegistry Registry;
        Quoin::RegisterEditingCommands(Registry);
        Quoin::TextEditor Editor;
        Quoin::MemoryClipboard Clipboard;
        Quoin::CommandContext Context{Editor, Clipboard};
        const auto Press = [&](Quoin::KeyChord Chord)
        {
            return Registry.Execute(Registry.FindBinding(Chord), Context);
        };

        using Key = Quoin::EditorKey;
        Editor.Reset("copy");
        Check(Press({Key::A, true}) && Press({Key::C, true}) && Clipboard.GetText() == "copy", "copy");
        Check(Press({Key::End}) && Press({Key::V, true}) && Text(Editor) == "copycopy", "paste");
        Check(Press({Key::Home, false, true}) && Press({Key::X, true}) && Text(Editor).empty(), "cut");
        Check(Press({Key::Z, true}) && Text(Editor) == "copycopy", "undo command");
        Check(Press({Key::Z, true, true}) && Text(Editor).empty(), "redo command");
        Check(!Press({Key::G, true}) && !Registry.Register("Edit.Copy", [](Quoin::CommandContext&) {}),
              "unbound keys and duplicate ids are rejected");
    }

    void CheckNavigation()
    {
        namespace Navigation = Quoin::Navigation;
        Quoin::TextEditor Editor;
        Editor.Reset("Cat cat\ncat");

        Check(Navigation::SelectNext(Editor, "cat", true) && Editor.GetSelection().Start == Quoin::TextPosition{0, 4},
              "case-sensitive find");
        Check(Navigation::SelectNext(Editor, "cat", true) && Navigation::SelectNext(Editor, "cat", true) &&
              Editor.GetSelection().Start == Quoin::TextPosition{0, 4}, "find wraps");
        Check(Navigation::SelectPrevious(Editor, "cat", false) &&
              Editor.GetSelection().Start == Quoin::TextPosition{0, 0}, "find previous ignoring case");
        Check(Navigation::ReplaceAndFind(Editor, "cat", "ox", false) && Text(Editor) == "ox cat\ncat" &&
              Editor.GetSelection().Start == Quoin::TextPosition{0, 3}, "replace one");
        Check(Navigation::ReplaceAll(Editor, "cat", "catcat", true) == 2 && Text(Editor) == "ox catcat\ncatcat",
              "replace all does not rescan replacements");
        Check(Editor.Undo() && Text(Editor) == "ox cat\ncat", "replace all undoes in one step");
        Check(!Navigation::SelectNext(Editor, "", true) && !Navigation::SelectNext(Editor, "dog", true) &&
              Navigation::ReplaceAll(Editor, "", "x", true) == 0, "nothing to find");
        Check(Navigation::SelectNext(Editor, "cat\ncat", true), "a query may span lines");
        Navigation::GoToLine(Editor, 99);
        Check(Editor.GetCursor() == Quoin::TextPosition{1, 0}, "go to line is clamped");
        Navigation::GoToLine(Editor, 0);
        Check(Editor.GetCursor() == Quoin::TextPosition{0, 0}, "line numbers start at one");
    }

    class MemoryStorage : public Quoin::DocumentStorage
    {
    public:
        std::optional<std::string> Load(const std::filesystem::path& Path) override
        {
            const auto Found = Files.find(Path);
            return Found == Files.end() ? std::nullopt : std::optional<std::string>(Found->second);
        }

        bool Save(const std::filesystem::path& Path, std::string_view Contents) override
        {
            if (Fail)
            {
                return false;
            }
            Files[Path] = Contents;
            return true;
        }

        std::map<std::filesystem::path, std::string> Files;
        bool Fail = false;
    };

    void CheckDocuments()
    {
        Quoin::EventBus Bus;
        MemoryStorage Storage;
        Quoin::DocumentManager Documents(Bus, Storage);
        int Opened = 0;
        int Changed = 0;
        int Saved = 0;
        int Closed = 0;
        const auto A = Bus.Subscribe<Quoin::DocumentOpenedEvent>([&](const auto&) { ++Opened; });
        const auto B = Bus.Subscribe<Quoin::DocumentChangedEvent>([&](const auto&) { ++Changed; });
        const auto C = Bus.Subscribe<Quoin::DocumentSavedEvent>([&](const auto&) { ++Saved; });
        const auto D = Bus.Subscribe<Quoin::DocumentClosedEvent>([&](const auto&) { ++Closed; });

        Check(!Documents.Open("Missing.txt") && Opened == 0, "a missing file does not open");

        const std::array<std::string, 6> Samples{"", "a\nb\n", "a\r\nb\r\n", "\xEF\xBB\xBF" "a\r\nb",
                                                 "a\r\nb\nc\r", "no break"};
        for (std::size_t Index = 0; Index < Samples.size(); ++Index)
        {
            const std::filesystem::path Path = "Sample" + std::to_string(Index);
            Storage.Files[Path] = Samples[Index];
            Quoin::Document* Loaded = Documents.Open(Path);
            Check(Loaded && !Loaded->IsModified() && Documents.Save(Loaded->GetId()) &&
                  Storage.Files[Path] == Samples[Index], "contents round-trip unchanged");
        }

        Quoin::Document* Windows = Documents.Open("Sample2");
        Check(Windows && Windows->GetLineEnding() == Quoin::LineEnding::CrLf && Documents.GetCount() == 6,
              "an open file is not opened twice");
        const Quoin::DocumentId Id = Windows->GetId();
        Windows->GetEditor().SetCursor({1, 1});
        Windows->GetEditor().Insert("\nc");
        Check(Windows->IsModified() && Changed > 0, "editing marks the document modified");
        Check(!Documents.Close(Id), "a modified document is not closed silently");
        Storage.Fail = true;
        const int SavedBefore = Saved;
        Check(!Documents.Save(Id) && Windows->IsModified() && Saved == SavedBefore, "failed save keeps the changes");
        Storage.Fail = false;
        Check(Documents.Save(Id) && !Windows->IsModified() && Storage.Files["Sample2"] == "a\r\nb\r\nc\r\n",
              "save keeps CRLF");
        Windows->GetEditor().Insert("d");
        Check(Windows->IsModified() && Windows->GetEditor().Undo() && !Windows->IsModified(),
              "undo back to the saved text clears the modified flag");

        Quoin::Document& Fresh = Documents.New();
        Fresh.GetEditor().Insert("x");
        Check(!Documents.Save(Fresh.GetId()), "a new document needs a path");
        Check(!Documents.SaveAs(Fresh.GetId(), "Sample2"), "save as cannot take an open file");
        Check(Documents.SaveAs(Fresh.GetId(), "Fresh") && Storage.Files["Fresh"] == "x", "save as");
        Check(Documents.Close(Id) && !Documents.Find(Id) && Closed == 1 && Opened == 7 && Saved > 0,
              "close and events");
    }

    void CheckFiles()
    {
        namespace Files = std::filesystem;
        const auto Unique = std::chrono::steady_clock::now().time_since_epoch().count();
        const Files::path Directory = Files::temp_directory_path() / ("QuoinEditor" + std::to_string(Unique));
        Files::create_directory(Directory);
        const Files::path File = Directory / "Text.txt";
        const std::string Contents("\xEF\xBB\xBF" "one\r\ntwo\0\r\n", 15);

        Quoin::FileDocumentStorage Storage;
        Check(!Storage.Load(File) && !Storage.Load(Directory), "missing files and directories do not load");
        Check(Storage.Save(File, Contents) && Storage.Load(File) == Contents, "bytes round-trip");
        Files::permissions(File, Files::perms::owner_all);
        Check(Storage.Save(File, "new") && Files::status(File).permissions() == Files::perms::owner_all,
              "save keeps permissions");
        Check(!Storage.Save(Directory / "Absent" / "Text.txt", "x") && !Storage.Save(Directory, "x"),
              "unwritable targets fail");

        std::error_code Error;
        const Files::path Link = Directory / "Link";
        Files::create_symlink(File, Link, Error);
        if (!Error)
        {
            Check(Storage.Save(Link, "linked") && Files::is_symlink(Link) && Storage.Load(File) == "linked",
                  "save follows symbolic links");
        }
        Check(std::distance(Files::directory_iterator(Directory), Files::directory_iterator()) == (Error ? 1 : 2),
              "no temporary files remain");
        Files::remove_all(Directory, Error);
    }

    class WordProvider : public Quoin::CompletionProvider
    {
    public:
        std::vector<Quoin::CompletionItem> Complete(const Quoin::TextBuffer&, Quoin::TextPosition) override
        {
            return {{"print", "print", ""}, {"printf", "printf", ""}};
        }
    };

    void CheckExtensions()
    {
        Quoin::TextEditor Editor;
        Editor.Reset("x = pri");
        Editor.Move(Move::LineEnd);

        Quoin::CompletionSession Completion;
        Check(!Completion.Request(Editor) && !Completion.Apply(Editor), "no providers means no items");
        Completion.AddProvider(std::make_shared<WordProvider>());
        Check(Completion.Request(Editor) && Completion.Select(1) && !Completion.Select(2), "request and select");
        Check(Completion.Apply(Editor) && Text(Editor) == "x = printf", "apply replaces the word");
        Completion.Request(Editor);
        Editor.Insert(";");
        Check(!Completion.Apply(Editor), "stale completion is rejected");

        int State = 0;
        const Quoin::PlainTextHighlighter Highlighter;
        Check(Highlighter.Highlight("abc", State).size() == 1 && Highlighter.Highlight("", State).empty(),
              "plain text tokens");

        using Severity = Quoin::DiagnosticSeverity;
        Quoin::DiagnosticStore Diagnostics;
        Diagnostics.Set(1, {{Severity::Warning, {{0, 0}, {2, 0}}, "w"}, {Severity::Error, {{1, 0}, {1, 1}}, "e"}});
        Check(Diagnostics.FindOnLine(1, 1)->Message == "e" && Diagnostics.FindOnLine(1, 2)->Message == "w" &&
              !Diagnostics.FindOnLine(1, 3) && !Diagnostics.FindOnLine(2, 0), "diagnostics by line");
        Diagnostics.Clear(1);
        Check(Diagnostics.Get(1).empty(), "diagnostics clear");

        Quoin::ConfigurationStore Store;
        Store.Set("Editor.TabSize", "2");
        Store.Set("Editor.InsertSpaces", "false");
        Store.Set("Editor.ShowLineNumbers", "maybe");
        const auto Settings = Quoin::EditorSettings::From(Store);
        Check(Settings.TabSize == 2 && !Settings.InsertSpaces && Settings.ShowLineNumbers, "settings are read");
    }
}

int RunEditorChecks()
{
    FailureCount = 0;
    CheckEditing();
    CheckUtf8();
    CheckCommands();
    CheckNavigation();
    CheckDocuments();
    CheckFiles();
    CheckExtensions();
    return FailureCount;
}
