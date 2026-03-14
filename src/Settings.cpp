#include "PCH.h"

#include "Settings.h"

namespace vremap
{
    std::filesystem::path Settings::GetIniPath()
    {
        auto path = SKSE::log::log_directory();
        if (!path) {
            stl::report_and_fail("Failed to find SKSE log directory for INI path"sv);
        }
        *path /= std::format("{}.ini", Plugin::NAME);
        return *path;
    }

    void Settings::Load()
    {
        const auto iniPath = GetIniPath();
        logger::info("Loading settings from: {}", iniPath.string());

        CSimpleIniA ini;
        ini.SetUnicode();

        if (ini.LoadFile(iniPath.string().c_str()) < 0) {
            logger::warn("INI file not found or unreadable; using defaults");
            return;
        }

        enabled = ini.GetBoolValue("General", "bEnabled", true);
        debugLog = ini.GetBoolValue("General", "bDebugLog", false);

        LoadHandMappings(ini, "LeftHand", leftMappings);
        LoadHandMappings(ini, "RightHand", rightMappings);

        logger::info("Settings loaded — enabled={}, debugLog={}", enabled, debugLog);
        for (std::size_t i = 0; i < kMaxMappingsPerHand; ++i) {
            if (leftMappings[i].active) {
                logger::info("  LeftHand[{}]: bit {} -> scancode 0x{:02X}", i + 1, leftMappings[i].bitIndex, leftMappings[i].scancode);
            }
            if (rightMappings[i].active) {
                logger::info("  RightHand[{}]: bit {} -> scancode 0x{:02X}", i + 1, rightMappings[i].bitIndex, rightMappings[i].scancode);
            }
        }
    }

    void Settings::LoadHandMappings(CSimpleIniA& a_ini, const char* a_section, ButtonMapping* a_mappings)
    {
        for (std::size_t i = 0; i < kMaxMappingsPerHand; ++i) {
            auto bitKey = std::format("iButton{}_Bit", i + 1);
            auto scKey = std::format("iButton{}_Scancode", i + 1);

            const long bitVal = a_ini.GetLongValue(a_section, bitKey.c_str(), -1);
            const long scVal = a_ini.GetLongValue(a_section, scKey.c_str(), -1);

            if (bitVal >= 0 && scVal >= 0) {
                a_mappings[i].bitIndex = static_cast<std::uint32_t>(bitVal);
                a_mappings[i].scancode = static_cast<std::uint16_t>(scVal);
                a_mappings[i].active = true;
            }
        }
    }
}
