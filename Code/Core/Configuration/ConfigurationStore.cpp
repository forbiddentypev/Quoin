#include <PCH/PCH.h>
#include <Core/Configuration/ConfigurationStore.h>

namespace Quoin
{
    bool ConfigurationStore::IsValidKey(std::string_view Key) noexcept
    {
        return !Key.empty() && Key.front() != '#' && Key.find_first_of("=\r\n") == std::string_view::npos;
    }

    bool ConfigurationStore::IsValidValue(std::string_view Value) noexcept
    {
        return Value.find_first_of("\r\n") == std::string_view::npos;
    }

    bool ConfigurationStore::Set(std::string_view Key, std::string_view Value)
    {
        if (!IsValidKey(Key) || !IsValidValue(Value))
        {
            return false;
        }
        Values.insert_or_assign(std::string(Key), std::string(Value));
        return true;
    }

    std::optional<std::string> ConfigurationStore::Get(std::string_view Key) const
    {
        const auto Found = Values.find(Key);
        if (Found == Values.end())
        {
            return std::nullopt;
        }
        return Found->second;
    }

    std::string ConfigurationStore::GetOr(std::string_view Key, std::string_view Fallback) const
    {
        const auto Found = Values.find(Key);
        return Found == Values.end() ? std::string(Fallback) : Found->second;
    }

    bool ConfigurationStore::Contains(std::string_view Key) const
    {
        return Values.find(Key) != Values.end();
    }

    bool ConfigurationStore::Remove(std::string_view Key)
    {
        const auto Found = Values.find(Key);
        if (Found == Values.end())
        {
            return false;
        }
        Values.erase(Found);
        return true;
    }
}
