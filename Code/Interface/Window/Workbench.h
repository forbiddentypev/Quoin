#pragma once

#include <PCH/PCH.h>
#include <Interface/Output/BuildOutput.h>
#include <Interface/Panels/EditorPanel.h>
#include <Interface/Terminal/TerminalPanel.h>
#include <Interface/Window/EditorWindow.h>

#include <Core/Core.h>
#include <Editor/Editor.h>
#include <Language/Language.h>
#include <Platform/Platform.h>

namespace Quoin
{
    // The window's contents: title bar, toolbar, activity bar, dockable panels
    // and status bar. It presents the other systems and holds no logic of theirs.
    class Workbench
    {
    public:
        Workbench(Application& InApp, EditorWindow& InWindow);

        // Opens a file or imports a folder, as given on the command line.
        bool OpenInitial(const std::filesystem::path& Path);
        void Draw(bool CloseRequested);
        bool WantsExit() const noexcept { return Exit; }
        std::string GetTitle();

    private:
        enum class Activity { Explorer, Search, SourceControl, Build, Run, Extensions, Settings };
        enum class Panel { Side, Editor, Outline, Properties, Terminal, Output, Problems, DebugConsole, Count };
        enum class Dialog
        {
            None, OpenFile, ImportFolder, NewFolder, SaveAs, Overwrite, ConfirmClose, External, GoToLine, RunCommand
        };

        struct Item
        {
            EditorViewState View;
            std::vector<Diagnostic> Checks;
            std::vector<LanguageSymbol> Symbols;
            std::optional<std::size_t> Analysed;
        };

        // Chrome, in Window/.
        void DrawTitleBar();
        void DrawToolbar();
        void DrawActivityBar();
        void DrawStatusBar();
        void DrawDockSpace();
        void DrawDialog();
        void HandleShortcuts();
        bool BeginPanel(Panel Which, const char* Name);
        void EndPanel();

        // Panels, in Explorer/, Tabs/ and Panels/.
        void DrawSide();
        void DrawExplorer();
        void DrawTree(const std::filesystem::path& Directory);
        void DrawSearch();
        void DrawSettings();
        void DrawEditorArea();
        void DrawOutline();
        void DrawProperties();
        void DrawProblems();

        // Actions.
        void NewDocument();
        bool OpenFile(const std::filesystem::path& Path);
        void OpenAt(const std::filesystem::path& Path, std::size_t Line, std::size_t Column);
        void SetFolder(const std::filesystem::path& Directory);
        void ImportFolder();
        void Save(DocumentId Id);
        void SaveAs(DocumentId Id, const std::filesystem::path& Path, bool Overwrite);
        void CloseDocument(DocumentId Id);
        void Discard(DocumentId Id);
        void AfterSave(DocumentId Id);
        void RequestExit();
        void ContinueExit();
        void StartBuild();
        void RunProgram();
        void Stop();
        void Edit(std::string_view Command);
        void Ask(Dialog Which, DocumentId Subject = 0, std::string Text = {});
        void Poll();
        void Analyse();
        std::size_t CountProblems() const;

        Document* GetCurrent() { return Documents.Find(Current); }

        Application& App;
        EditorWindow& Window;
        FileDocumentStorage Storage;
        DocumentManager Documents;
        DiagnosticStore Diagnostics;
        LanguageRegistry Languages;
        EditorPanel Text;
        TerminalPanel Terminal;
        BuildOutput Builder;
        FolderDialog Chooser;

        std::map<DocumentId, Item> Items;
        DocumentId Current = 0;
        std::optional<DocumentId> SelectTab;

        std::filesystem::path Folder;
        std::string Branch;
        std::map<std::filesystem::path, std::vector<DirectoryEntry>> Listings;

        Activity View = Activity::Explorer;
        std::array<bool, static_cast<std::size_t>(Panel::Count)> Visible{};
        BuildProfile Profile = BuildProfile::Debug;
        std::string RunLine;

        Dialog Open = Dialog::None;
        DocumentId DialogSubject = 0;
        // Set when a document is to close once its save succeeds.
        std::optional<DocumentId> CloseAfterSave;
        std::filesystem::path DialogPath;
        std::array<char, 1024> DialogText{};
        bool DialogAppeared = false;
        std::string Message;

        std::array<char, 256> SearchQuery{};
        bool SearchCaseSensitive = false;
        bool Searched = false;
        std::vector<Navigation::FileMatch> Matches;

        std::optional<FileDetails> Details;
        std::filesystem::path DetailsPath;

        std::chrono::steady_clock::time_point LastPoll{};
        int Frames = 0;
        bool ResetLayout = true;
        bool Exiting = false;
        bool Exit = false;
    };
}
