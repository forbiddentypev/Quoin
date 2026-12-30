#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // One child process attached to a pseudo-terminal, read without blocking.
    // Implemented for Linux and macOS; Start fails elsewhere.
    class Process
    {
    public:
        Process() = default;
        ~Process() { Stop(); }

        Process(const Process&) = delete;
        Process& operator=(const Process&) = delete;

        // Arguments[0] is the program's full path.
        bool Start(const std::vector<std::string>& Arguments, const std::filesystem::path& WorkingDirectory);
        // An interactive shell.
        bool StartShell(const std::filesystem::path& WorkingDirectory);
        // Runs a command line through the shell and exits with its status.
        bool StartCommand(const std::string& CommandLine, const std::filesystem::path& WorkingDirectory);

        bool Write(std::string_view Input);
        // Sends Ctrl+C to the foreground job.
        void Interrupt() { Write("\x03"); }
        // Returns whatever output is waiting and notices when the child ends.
        std::string Read();
        // Kills the child and its process group.
        void Stop() noexcept;

        bool IsRunning() const noexcept { return Child > 0; }
        // Set once the child has ended; 128 plus the signal if it was killed.
        std::optional<int> GetExitCode() const noexcept { return ExitCode; }

    private:
        int Child = 0;
        int Terminal = -1;
        std::optional<int> ExitCode;
    };

    // Turns terminal output into plain lines: escape sequences are removed, and
    // carriage return and backspace are applied. Keeps the latest 2000 lines.
    class OutputText
    {
    public:
        void Append(std::string_view Bytes);
        void Clear();
        const std::vector<std::string>& GetLines() const noexcept { return Lines; }

    private:
        enum class State { Text, Escape, Control, Command, CommandEscape, Skip };

        std::vector<std::string> Lines{""};
        std::size_t Column = 0;
        State Current = State::Text;
    };

    // Quotes a string so the shell reads it as one word.
    std::string QuoteForShell(std::string_view Text);
}
