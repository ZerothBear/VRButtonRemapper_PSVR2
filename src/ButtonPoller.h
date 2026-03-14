#pragma once

#include <atomic>
#include <thread>

#include "Settings.h"

namespace vremap
{
    class ButtonPoller
    {
    public:
        static ButtonPoller& GetSingleton();

        void Start();
        void Stop();

    private:
        ButtonPoller() = default;
        ~ButtonPoller();

        ButtonPoller(const ButtonPoller&) = delete;
        ButtonPoller& operator=(const ButtonPoller&) = delete;

        void PollLoop();
        void ProcessHand(vr::IVRSystem* a_vrSystem, vr::TrackedDeviceIndex_t a_device,
            std::uint64_t& a_prevState, const ButtonMapping* a_mappings, const char* a_handName);
        static void SendKey(std::uint16_t a_scancode, bool a_keyUp);

        std::atomic<bool> running_{ false };
        std::thread       thread_;
        std::uint64_t     prevLeftState_{ 0 };
        std::uint64_t     prevRightState_{ 0 };
    };
}
