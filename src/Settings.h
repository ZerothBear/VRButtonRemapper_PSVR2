#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <ClibUtil/simpleINI.hpp>

#include "REX/REX/Singleton.h"

namespace vremap
{
    struct ButtonMapping
    {
        std::uint32_t bitIndex{ 0 };
        std::uint16_t scancode{ 0 };
        bool          active{ false };
    };

    static constexpr std::size_t kMaxMappingsPerHand = 4;

    class Settings : public REX::Singleton<Settings>
    {
    public:
        static std::filesystem::path GetIniPath();
        void Load();

        bool enabled{ true };
        bool debugLog{ false };

        ButtonMapping leftMappings[kMaxMappingsPerHand]{};
        ButtonMapping rightMappings[kMaxMappingsPerHand]{};

    private:
        void LoadHandMappings(CSimpleIniA& a_ini, const char* a_section, ButtonMapping* a_mappings);
    };
}
