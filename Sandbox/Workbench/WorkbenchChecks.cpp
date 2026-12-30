#include <PCH/PCH.h>
#include <Code/Code.h>

#include "WorkbenchChecks.h"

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

    void WriteText(const std::filesystem::path& Path, std::string_view Text)
    {
        std::ofstream Stream(Path, std::ios::binary);
        Stream << Text;
    }

    void CheckCharacters()
    {
        Quoin::TextEditor Editor;
        // e + combining accent, a flag, a joined family emoji, x
        const std::string Sample = "e\xCC\x81" "\xF0\x9F\x87\xBA\xF0\x9F\x87\xAC"
                                   "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9" "x";
        Editor.Reset(Sample);
        std::vector<std::size_t> Stops;
        for (int Step = 0; Step < 4; ++Step)
        {
            Editor.Move(Quoin::CursorMovement::Right);
            Stops.push_back(Editor.GetCursor().Column);
        }
        Check(Stops == std::vector<std::size_t>{3, 11, 22, 23}, "cursor steps over whole characters");
        Editor.Backspace();
        Editor.Backspace();
        Check(Editor.GetBuffer().GetText() == Sample.substr(0, 11), "backspace removes a whole emoji sequence");

        Check(Quoin::Utf8::VisualColumn("a\tb", 2, 4) == 4 && Quoin::Utf8::IndexOfVisualColumn("a\tb", 4, 4) == 2 &&
              Quoin::Utf8::IndexOfVisualColumn("a\tb", 3, 4) == 1, "tab stops");
        Editor.Reset("\tx\nabcdefgh");
        Editor.SetCursor({0, 2});
        Editor.Move(Quoin::CursorMovement::Down);
        Check(Editor.GetCursor().Column == 5, "vertical movement follows screen columns");

        // Greek and Cyrillic capitals against their small forms.
        Editor.Reset("\xCE\xA9 \xD0\x96 \xC3\x89");
        namespace Navigation = Quoin::Navigation;
        Check(Navigation::SelectNext(Editor, "\xCF\x89", false) && Navigation::SelectNext(Editor, "\xD0\xB6", false) &&
              Navigation::SelectNext(Editor, "\xC3\xA9", false) && Editor.GetSelection().Start.Column == 6,
              "case folding beyond ASCII");
    }

    void CheckHistory()
    {
        Quoin::TextEditor Editor;
        Editor.SetUndoLimit(2);
        const std::size_t Start = Editor.GetRevision();
        Editor.Insert("a\n");
        Editor.Insert("b\n");
        Editor.Insert("c\n");
        Check(Editor.Undo() && Editor.Undo() && !Editor.Undo() && Editor.GetBuffer().GetText() == "a\n",
              "history is bounded");
        Check(Editor.GetRevision() != Start, "dropped history does not look unmodified");
    }

    void CheckExternalChanges(const std::filesystem::path& Directory)
    {
        Quoin::EventBus Bus;
        Quoin::FileDocumentStorage Storage;
        Quoin::DocumentManager Documents(Bus, Storage);
        const std::filesystem::path File = Directory / "Shared.txt";
        WriteText(File, "one");
        Quoin::Document* Opened = Documents.Open(File);
        const Quoin::DocumentId Id = Opened->GetId();
        Opened->GetEditor().Insert("mine ");
        WriteText(File, "theirs");
        Check(Documents.HasExternalChange(Id) && !Documents.Save(Id) && Storage.Load(File) == "theirs",
              "another program's change is not overwritten");
        Check(Documents.Reload(Id) && Opened->GetEditor().GetBuffer().GetText() == "theirs" && !Opened->IsModified(),
              "reload");
        WriteText(File, "again");
        Check(Documents.Save(Id, true) && Storage.Load(File) == "theirs" && !Documents.HasExternalChange(Id),
              "explicit overwrite");
        WriteText(Directory / "Other.txt", "keep");
        Check(!Documents.SaveAs(Id, Directory / "Other.txt") && Documents.SaveAs(Id, Directory / "Other.txt", true),
              "save as asks before replacing a file");
    }

    std::string Coloured(const Quoin::LanguageSupport& Language, std::string_view Line, int& State,
                         Quoin::TokenType Type)
    {
        std::string Result;
        for (const Quoin::Token& Part : Language.Highlight(Line, State))
        {
            if (Part.Type == Type)
            {
                Result += std::string(Line.substr(Part.Start, Part.Length)) + "|";
            }
        }
        return Result;
    }

    void CheckLanguages()
    {
        using Type = Quoin::TokenType;
        Quoin::LanguageRegistry Registry;
        const Quoin::LanguageSupport& Cpp = Registry.Find("Game.cpp");
        Check(Cpp.GetName() == "C++" && Registry.Find("CMakeLists.txt").GetName() == "CMake" &&
              Registry.Find("notes.md").GetName() == "Plain Text", "language detection");

        int State = 0;
        Check(Coloured(Cpp, "#include <a/b.h>", State, Type::String) == "<a/b.h>|", "include path");
        Check(Coloured(Cpp, "int x = 42; // hi", State, Type::Keyword) == "int|", "keywords");
        Check(Coloured(Cpp, "a /* start", State, Type::Comment) == "/* start|" && State != 0 &&
              Coloured(Cpp, "end */ return", State, Type::Comment) == "end */|" && State == 0, "block comment");
        Coloured(Cpp, "auto s = R\"x(one", State, Type::String);
        Check(Coloured(Cpp, ")\" two)x\"; int", State, Type::String) == ")\" two)x\"|" && State == 0, "raw string");

        Quoin::TextEditor Editor;
        Quoin::HighlightCache Cache;
        Editor.Reset("x\ny\nz");
        Check(Cache.Highlight(Editor, Cpp, 2).front().Type == Type::Identifier, "cache");
        Editor.Insert("/*");
        Check(Cache.Highlight(Editor, Cpp, 2).front().Type == Type::Comment, "edit invalidates later lines");
        Editor.Undo();
        Check(Cache.Highlight(Editor, Cpp, 2).front().Type == Type::Identifier, "undo invalidates later lines");

        const Quoin::TextBuffer Source(
            "#include <x.h>\nnamespace N {\nclass Game : public Application {\npublic:\n    Game() = default;\n"
            "    virtual void OnInit() override {\n        if (a) { Log(\"}\"); }\n    }\n"
            "    void OnUpdate(float dt) override;\n};\n}\nint main() { return Run(); }\n");
        std::string Names;
        for (const Quoin::LanguageSymbol& Symbol : Cpp.FindSymbols(Source))
        {
            Names += Symbol.Name + "@" + std::to_string(Symbol.Position.Line) + ";";
        }
        Check(Names == "Game@2;Game()@4;OnInit()@5;OnUpdate(float dt)@8;main()@11;", "outline: " + Names);
        Check(Cpp.Check(Source).empty(), "balanced source has no diagnostics");
        Check(Cpp.Check(Quoin::TextBuffer("f(\")\"; // )")).size() == 1 &&
              Cpp.Check(Quoin::TextBuffer("}")).size() == 1, "bracket problems");

        Quoin::WordCompletionProvider Words(Cpp);
        const auto Items = Words.Complete(Quoin::TextBuffer("returnValue\nret"), {1, 3});
        Check(Items.size() == 2 && Items[0].InsertText == "return" && Items[1].InsertText == "returnValue",
              "completion words and keywords");
    }

    void CheckBuildAndTools(const std::filesystem::path& Directory)
    {
        const auto Gcc = Quoin::ParseCompilerMessage("/a/b.cpp:12:5: error: expected ';'");
        Check(Gcc && Gcc->Line == 12 && Gcc->Column == 5 && Gcc->IsError && Gcc->File == "/a/b.cpp" &&
              Gcc->Text == "expected ';'", "GCC message");
        const auto Msvc = Quoin::ParseCompilerMessage("C:\\a.cpp(3,7): warning C4100: unused");
        Check(Msvc && Msvc->Line == 3 && Msvc->Column == 7 && !Msvc->IsError && Msvc->Text == "unused",
              "MSVC message");
        Check(!Quoin::ParseCompilerMessage("[100%] Built target error") &&
              !Quoin::ParseCompilerMessage("make: error: nothing"), "ordinary output is not a message");
        Check(!Quoin::MakeCMakeBuildCommand(Directory, Quoin::BuildProfile::Debug), "no CMake project");

        std::filesystem::create_directories(Directory / "Tree" / ".git");
        std::filesystem::create_directories(Directory / "Tree" / "Source");
        WriteText(Directory / "Tree" / ".git" / "HEAD", "ref: refs/heads/feature/x\n");
        WriteText(Directory / "Tree" / "Source" / "a.txt", "first\nNeedle here\n");
        WriteText(Directory / "Tree" / "b.txt", "nothing");
        Check(Quoin::ReadGitBranch(Directory / "Tree" / "Source") == "feature/x", "git branch");
        const auto Entries = Quoin::ListDirectory(Directory / "Tree");
        Check(Entries.size() == 3 && Entries[0].IsDirectory && !Entries[2].IsDirectory, "folders first");
        const auto Matches = Quoin::Navigation::SearchFiles(Directory / "Tree", "needle", false);
        Check(Matches.size() == 1 && Matches[0].Line == 1 && Matches[0].Column == 0, "folder search");
        const auto Details = Quoin::GetFileDetails(Directory / "Tree" / "b.txt");
        Check(Details && Details->Size == 7 && Details->Modified.size() == 16, "file details");

        Quoin::OutputText Output;
        Output.Append("\x1b[32mgreen\x1b[0m\r\nab\bc\rx");
        Check(Output.GetLines().size() == 2 && Output.GetLines()[0] == "green" && Output.GetLines()[1] == "xc",
              "terminal text");
    }

#if defined(__linux__) || defined(__APPLE__)
    std::string ReadUntilExit(Quoin::Process& Running)
    {
        std::string Output;
        const auto Deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
        while (Running.IsRunning() && std::chrono::steady_clock::now() < Deadline)
        {
            Output += Running.Read();
        }
        return Output;
    }

    void CheckProcesses(const std::filesystem::path& Directory)
    {
        Quoin::Process Running;
        Check(Running.StartCommand("echo " + Quoin::QuoteForShell("it's $HOME") + "; exit 3", Directory), "start");
        Check(ReadUntilExit(Running).find("it's $HOME") != std::string::npos && Running.GetExitCode() == 3,
              "output and exit code");
        Check(Running.StartShell(Directory) && Running.Write("echo $((6*7)); exit\n"), "shell");
        Check(ReadUntilExit(Running).find("42") != std::string::npos, "shell input");
        Check(Running.StartCommand("sleep 30", Directory), "long command");
        Running.Stop();
        Check(!Running.IsRunning() && Running.GetExitCode().has_value(), "stop");
    }
#endif
}

int RunWorkbenchChecks()
{
    namespace Files = std::filesystem;
    FailureCount = 0;
    const auto Unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const Files::path Directory = Files::temp_directory_path() / ("QuoinWorkbench" + std::to_string(Unique));
    Files::create_directory(Directory);

    CheckCharacters();
    CheckHistory();
    CheckExternalChanges(Directory);
    CheckLanguages();
    CheckBuildAndTools(Directory);
#if defined(__linux__) || defined(__APPLE__)
    CheckProcesses(Directory);
#endif

    std::error_code Error;
    Files::remove_all(Directory, Error);
    return FailureCount;
}
