#include "PCH.h"

#include "ButtonPoller.h"

#include "RE/B/BSOpenVR.h"

namespace vremap
{
    ButtonPoller& ButtonPoller::GetSingleton()
    {
        static ButtonPoller instance;
        return instance;
    }

    ButtonPoller::~ButtonPoller()
    {
        Stop();
    }

    void ButtonPoller::Start()
    {
        if (running_.exchange(true)) {
            return;
        }

        logger::info("ButtonPoller starting poll thread");
        thread_ = std::thread([this]() { PollLoop(); });
    }

    void ButtonPoller::Stop()
    {
        running_.store(false);
        if (thread_.joinable()) {
            thread_.join();
        }
    }

    void ButtonPoller::PollLoop()
    {
        using namespace std::chrono_literals;

        const auto* settings = Settings::GetSingleton();

        // Wait for OpenVR to be available
        vr::IVRSystem* vrSystem = nullptr;
        while (running_.load() && !vrSystem) {
            vrSystem = RE::BSOpenVR::GetIVRSystem();
            if (!vrSystem) {
                std::this_thread::sleep_for(500ms);
            }
        }

        if (!vrSystem) {
            logger::error("ButtonPoller: OpenVR system not available, aborting");
            return;
        }

        logger::info("ButtonPoller: OpenVR system acquired, polling active");

        auto* bsOpenVR = RE::BSOpenVR::GetSingleton();
        auto lastDebugLog = std::chrono::steady_clock::now();

        while (running_.load()) {
            if (!settings->enabled) {
                std::this_thread::sleep_for(100ms);
                continue;
            }

            // Get tracked device indices for left/right controllers
            auto leftIdx = bsOpenVR->GetTrackedDeviceIndexForHand(false);
            auto rightIdx = bsOpenVR->GetTrackedDeviceIndexForHand(true);

            vr::VRControllerState_t leftState{};
            vr::VRControllerState_t rightState{};

            bool leftValid = (leftIdx != vr::k_unTrackedDeviceIndexInvalid) &&
                vrSystem->GetControllerState(leftIdx, &leftState, sizeof(leftState));
            bool rightValid = (rightIdx != vr::k_unTrackedDeviceIndexInvalid) &&
                vrSystem->GetControllerState(rightIdx, &rightState, sizeof(rightState));

            // Debug logging — once per second
            if (settings->debugLog) {
                auto now = std::chrono::steady_clock::now();
                if (now - lastDebugLog >= 1s) {
                    lastDebugLog = now;
                    if (leftValid || rightValid) {
                        logger::info("ButtonPoller: L=0x{:016X} R=0x{:016X}",
                            leftValid ? leftState.ulButtonPressed : 0ULL,
                            rightValid ? rightState.ulButtonPressed : 0ULL);
                    }
                }
            }

            // Process button state transitions
            if (leftValid) {
                ProcessHand(vrSystem, leftIdx, prevLeftState_,
                    settings->leftMappings, "Left");
                prevLeftState_ = leftState.ulButtonPressed;
            }

            if (rightValid) {
                ProcessHand(vrSystem, rightIdx, prevRightState_,
                    settings->rightMappings, "Right");
                prevRightState_ = rightState.ulButtonPressed;
            }

            std::this_thread::sleep_for(4ms);  // ~250Hz
        }

        logger::info("ButtonPoller: poll thread exiting");
    }

    void ButtonPoller::ProcessHand(
        [[maybe_unused]] vr::IVRSystem* a_vrSystem,
        [[maybe_unused]] vr::TrackedDeviceIndex_t a_device,
        std::uint64_t& a_prevState,
        const ButtonMapping* a_mappings,
        const char* a_handName)
    {
        // Re-read current state for the comparison
        vr::VRControllerState_t state{};
        if (!a_vrSystem->GetControllerState(a_device, &state, sizeof(state))) {
            return;
        }

        const std::uint64_t current = state.ulButtonPressed;
        const std::uint64_t pressed = current & ~a_prevState;   // rising edge
        const std::uint64_t released = a_prevState & ~current;  // falling edge

        for (std::size_t i = 0; i < kMaxMappingsPerHand; ++i) {
            if (!a_mappings[i].active) {
                continue;
            }

            const std::uint64_t mask = 1ULL << a_mappings[i].bitIndex;

            if (pressed & mask) {
                logger::debug("ButtonPoller: {} bit {} PRESSED -> scancode 0x{:02X}",
                    a_handName, a_mappings[i].bitIndex, a_mappings[i].scancode);
                SendKey(a_mappings[i].scancode, false);
            }

            if (released & mask) {
                logger::debug("ButtonPoller: {} bit {} RELEASED -> scancode 0x{:02X}",
                    a_handName, a_mappings[i].bitIndex, a_mappings[i].scancode);
                SendKey(a_mappings[i].scancode, true);
            }
        }
    }

    void ButtonPoller::SendKey(std::uint16_t a_scancode, bool a_keyUp)
    {
        INPUT input{};
        input.type = INPUT_KEYBOARD;
        input.ki.wScan = a_scancode;
        input.ki.dwFlags = KEYEVENTF_SCANCODE;
        if (a_keyUp) {
            input.ki.dwFlags |= KEYEVENTF_KEYUP;
        }
        SendInput(1, &input, sizeof(INPUT));
    }
}
