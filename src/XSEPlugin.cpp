#include "PCH.h"

#include "ButtonPoller.h"
#include "Logging.h"
#include "Settings.h"

namespace
{
    void OnMessage(SKSE::MessagingInterface::Message* a_message)
    {
        if (a_message->type == SKSE::MessagingInterface::kDataLoaded) {
            logger::info("Data loaded — starting ButtonPoller");
            vremap::ButtonPoller::GetSingleton().Start();
        }
    }
}

SKSEPluginInfo(
        .Version = Plugin::VERSION,
        .Name = Plugin::NAME.data(),
        .Author = "spyde",
        .StructCompatibility = SKSE::StructCompatibility::Independent,
        .RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary);

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    vremap::ConfigureLogger(vremap::BuildDefaultLogLevel());

    auto* settings = vremap::Settings::GetSingleton();
    bool settingsLoadFailed = false;
    try {
        settings->Load();
    } catch (...) {
        settingsLoadFailed = true;
    }

    auto logLevel = vremap::BuildDefaultLogLevel();
    if (settings->debugLog) {
        logLevel = spdlog::level::debug;
    }
    vremap::ConfigureLogger(logLevel);
    if (settingsLoadFailed) {
        logger::warn("Exception caught when loading settings; defaults will be used");
    }

    logger::info("{} v{} initializing", Plugin::NAME, Plugin::VERSION.string());

    SKSE::Init(a_skse, false);

    if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage)) {
        stl::report_and_fail("Unable to register message listener."sv);
    }
    logger::info("Message listener registered — waiting for kDataLoaded");

    return true;
}
