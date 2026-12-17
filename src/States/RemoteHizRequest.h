#pragma once

#include <atomic>
#include <cstdint>

// A HiZ tapped on the touch screen, waiting for the command loop: the link
// task posts it, ActionDispatcher::run() takes it between command lines.
// Several taps before it is taken make one HiZ. Builds without the screen
// never post, so the check costs one atomic load.
class RemoteHizRequest {
public:
    // The Bus Pirate 6 loom on the Dock, IO0-IO7 (busPirate
    // boards/bitpirate_modes.DOCK_GPIOS). Leaving DIO resets nothing, so a
    // HiZ from the screen resets these, as the app's HiZ does.
    static constexpr uint8_t DOCK_GPIOS[8] = {13, 12, 11, 10, 18, 17, 16, 15};

    static void post() { flag().store(true); }
    static bool pending() { return flag().load(); }
    static bool take() { return flag().exchange(false); }

private:
    static std::atomic<bool>& flag() {
        static std::atomic<bool> requested{false};
        return requested;
    }
};
