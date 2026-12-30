#include <PCH/PCH.h>
#include <Editor/Commands/CommandRegistry.h>

namespace Quoin
{
    bool CommandRegistry::Register(std::string Id, Handler Action)
    {
        if (Id.empty() || !Action)
        {
            return false;
        }
        return Commands.try_emplace(std::move(Id), std::move(Action)).second;
    }

    bool CommandRegistry::Execute(std::string_view Id, CommandContext& Context) const
    {
        const auto Found = Commands.find(Id);
        if (Found == Commands.end())
        {
            return false;
        }
        Found->second(Context);
        return true;
    }

    bool CommandRegistry::Bind(KeyChord Chord, std::string_view Id)
    {
        if (Commands.find(Id) == Commands.end())
        {
            return false;
        }
        Bindings[Chord] = Id;
        return true;
    }

    std::string_view CommandRegistry::FindBinding(KeyChord Chord) const noexcept
    {
        const auto Found = Bindings.find(Chord);
        return Found == Bindings.end() ? std::string_view() : std::string_view(Found->second);
    }
}
