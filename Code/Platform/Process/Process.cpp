#include <PCH/PCH.h>
#include <Platform/Process/Process.h>

#if defined(__linux__) || defined(__APPLE__)
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <util.h>
#else
#include <pty.h>
#endif
extern char** environ;
#endif

namespace Quoin
{
    bool Process::StartShell(const std::filesystem::path& WorkingDirectory)
    {
        return Start({"/bin/sh", "-i"}, WorkingDirectory);
    }

    bool Process::StartCommand(const std::string& CommandLine, const std::filesystem::path& WorkingDirectory)
    {
        return Start({"/bin/sh", "-c", CommandLine}, WorkingDirectory);
    }

#if defined(__linux__) || defined(__APPLE__)
    bool Process::Start(const std::vector<std::string>& Arguments, const std::filesystem::path& WorkingDirectory)
    {
        Stop();
        ExitCode.reset();
        std::error_code Error;
        if (Arguments.empty() || !std::filesystem::is_directory(WorkingDirectory, Error))
        {
            return false;
        }

        // Everything the child needs is built before forking.
        std::vector<std::string> Variables{"TERM=dumb", "PS1=$ "};
        for (char** Entry = environ; *Entry; ++Entry)
        {
            const std::string_view Variable(*Entry);
            if (!Variable.starts_with("TERM=") && !Variable.starts_with("PS1=") && !Variable.starts_with("ENV="))
            {
                Variables.emplace_back(Variable);
            }
        }
        std::vector<char*> Environment;
        for (std::string& Variable : Variables)
        {
            Environment.push_back(Variable.data());
        }
        Environment.push_back(nullptr);
        std::vector<std::string> Copies = Arguments;
        std::vector<char*> Pointers;
        for (std::string& Argument : Copies)
        {
            Pointers.push_back(Argument.data());
        }
        Pointers.push_back(nullptr);
        const std::string Directory = WorkingDirectory.string();

        winsize Size{};
        Size.ws_col = 200;
        Size.ws_row = 50;
        int Master = -1;
        const pid_t Created = forkpty(&Master, nullptr, nullptr, &Size);
        if (Created < 0)
        {
            return false;
        }
        if (Created == 0)
        {
            if (chdir(Directory.c_str()) == 0)
            {
                execve(Pointers[0], Pointers.data(), Environment.data());
            }
            _exit(127);
        }
        fcntl(Master, F_SETFL, fcntl(Master, F_GETFL) | O_NONBLOCK);
        fcntl(Master, F_SETFD, FD_CLOEXEC);
        Child = Created;
        Terminal = Master;
        return true;
    }

    bool Process::Write(std::string_view Input)
    {
        while (Terminal >= 0 && !Input.empty())
        {
            const ssize_t Written = write(Terminal, Input.data(), Input.size());
            if (Written <= 0)
            {
                return false;
            }
            Input.remove_prefix(static_cast<std::size_t>(Written));
        }
        return Terminal >= 0;
    }

    std::string Process::Read()
    {
        std::string Output;
        std::array<char, 4096> Chunk{};
        const auto Drain = [&]
        {
            // Bounded, so a flood of output cannot freeze the caller.
            while (Terminal >= 0 && Output.size() < 256 * 1024)
            {
                const ssize_t Count = read(Terminal, Chunk.data(), Chunk.size());
                if (Count <= 0)
                {
                    break;
                }
                Output.append(Chunk.data(), static_cast<std::size_t>(Count));
            }
        };
        Drain();
        int Status = 0;
        if (Child > 0 && Output.size() < 256 * 1024 && waitpid(Child, &Status, WNOHANG) == Child)
        {
            Drain();
            ExitCode = WIFEXITED(Status) ? WEXITSTATUS(Status) : 128 + WTERMSIG(Status);
            Child = 0;
            close(Terminal);
            Terminal = -1;
        }
        return Output;
    }

    void Process::Stop() noexcept
    {
        if (Child > 0)
        {
            kill(-Child, SIGKILL);
            kill(Child, SIGKILL);
            int Status = 0;
            waitpid(Child, &Status, 0);
            ExitCode = 128 + SIGKILL;
            Child = 0;
        }
        if (Terminal >= 0)
        {
            close(Terminal);
            Terminal = -1;
        }
    }
#else
    bool Process::Start(const std::vector<std::string>&, const std::filesystem::path&) { return false; }
    bool Process::Write(std::string_view) { return false; }
    std::string Process::Read() { return {}; }
    void Process::Stop() noexcept {}
#endif
}
