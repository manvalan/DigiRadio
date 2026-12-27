// uses-cert: stamp-file GOLD D757-E478-C9FA-DA92
/// @file
/// Order of the prepare and the way back of the light sleep.
#include "composition/pausing_sleep_port.hpp"

#include <tuple>

#include "power/sleep_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD C90A-4FB2-22E4-84C9
PausingSleepPort::PausingSleepPort(const PausingSleepParts& parts) noexcept
    : parts_{parts}
{
}

// uses-cert: stamp GOLD 6AD9-9DAB-D1DD-AD03
platform::PlatformStatus PausingSleepPort::prepare()
{
    return parts_.chip.quiet()
        .and_then([this] { return pause(parts_.ble, power::kBlePauseWait); })
        .and_then([this] {
            return pause(parts_.network, power::kNetworkPauseWait);
        });
}

// uses-cert: stamp GOLD 75EE-63AC-8B64-1FA7
platform::WakeCause PausingSleepPort::sleep(
    const platform::SleepRequest& request)
{
    return parts_.chip.sleep(request);
}

// uses-cert: stamp GOLD A190-3197-B305-C27D
platform::PlatformStatus PausingSleepPort::resume()
{
    const platform::PlatformStatus woken = parts_.chip.wake();
    comeBack();
    return woken;
}

// uses-cert: stamp GOLD F551-EF2C-B479-AC2D
void PausingSleepPort::restart()
{
    // The wake decides nothing here: the coordinator restarts anyway.
    std::ignore = parts_.chip.wake();
    comeBack();
}

// uses-cert: stamp GOLD 6331-6CA6-F7E9-F41B
platform::PlatformStatus PausingSleepPort::pause(
    platform::IRadioPause& stack, core::Delay<core::ms> wait)
{
    stack.requestPause();
    core::Delay<core::ms> waited{0};
    while (stack.state() != platform::PauseState::Paused && waited < wait) {
        parts_.delay.wait(power::kPausePoll);
        waited = waited + power::kPausePoll;
    }
    if (stack.state() != platform::PauseState::Paused) {
        return std::unexpected{platform::PlatformError::Timeout};
    }
    return {};
}

// uses-cert: stamp GOLD 674A-9A0D-79E4-C464
void PausingSleepPort::comeBack()
{
    if (parts_.image.runningState() == boot::BootImageState::Valid) {
        parts_.chip.restart();
        return;
    }
    parts_.ble.requestResume();
    parts_.network.requestResume();
}

}  // namespace composition
