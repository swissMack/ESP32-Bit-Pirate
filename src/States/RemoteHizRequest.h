#pragma once

#include <atomic>

// A HiZ tapped on the touch screen, waiting for the command loop: the link
// task posts it, ActionDispatcher::run() takes it between command lines.
// Several taps before it is taken make one HiZ. Builds without the screen
// never post, so the check costs one atomic load.
class RemoteHizRequest {
public:
    static void post() { flag().store(true); }
    static bool pending() { return flag().load(); }
    static bool take() { return flag().exchange(false); }

private:
    static std::atomic<bool>& flag() {
        static std::atomic<bool> requested{false};
        return requested;
    }
};
