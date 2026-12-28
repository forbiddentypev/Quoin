#pragma once

#include <PCH/PCH.h>

namespace Quoin
{
    // In-memory string settings. Keys and values are restricted to single lines
    // so that every accepted entry can be persisted and read back unchanged.
    class ConfigurationStore
    {
    public:
        // Keys must be non-empty, not start with '#' and contain no '=' or line break.
        static bool IsValidKey(std::string_view Key) noexcept;
        static bool IsValidValue(std::string_view Value) noexcept;

        // Adds or replaces. Returns false if the key or value is invalid.
        bool Set(std::string_view Key, std::string_view Value);
        std::optional<std::string> Get(std::string_view Key) const;
        std::string GetOr(std::string_view Key, std::string_view Fallback) const;
        bool Contains(std::string_view Key) const;
        bool Remove(std::string_view Key);
        void Clear() noexcept { Values.clear(); }

        const std::map<std::string, std::string, std::less<>>& GetAll() const noexcept { return Values; }

    private:
        std::map<std::string, std::string, std::less<>> Values;
    };
}
