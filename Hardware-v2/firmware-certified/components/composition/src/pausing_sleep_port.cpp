// uses-cert: stamp-file GOLD 028B-66B7-3505-19A8
/// @file
/// Order of the prepare and the way back of the light sleep.
#include "composition/pausing_sleep_port.hpp"

#include <tuple>

#include "power/sleep_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD 5A80-4F09-A7C3-BE37
PausingSleepPort::PausingSleepPort(const PausingSleepParts& parts) noexcept
    : parts_{parts}
{
}

// uses-cert: stamp GOLD 55E0-6370-41A6-4AA8
platform::PlatformStatus PausingSleepPort::prepare()
{
    return pause(parts_.ble, power::kBlePauseWait)
        .and_then([this] {
            return pause(parts_.network, power::kNetworkPauseWait);
        })
        .and_then([this] { return parts_.chip.quiet(); });
}

// uses-cert: stamp GOLD 704D-F2CA-A065-B214
platform::WakeCause PausingSleepPort::sleep(
    const platform::SleepRequest& request)
{
    return parts_.chip.sleep(request);
}

// uses-cert: stamp GOLD 4242-51FD-24A7-4583
platform::PlatformStatus PausingSleepPort::resume()
{
    const platform::PlatformStatus woken = parts_.chip.wake();
    comeBack();
    return woken;
}

// uses-cert: stamp GOLD 7762-7874-BBE0-5BA9
void PausingSleepPort::restart()
{
    // The wake decides nothing here: the coordinator restarts anyway.
    std::ignore = parts_.chip.wake();
    comeBack();
}

// uses-cert: stamp GOLD E759-5F28-8B19-685B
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

// uses-cert: stamp GOLD 58D4-42A5-9516-8132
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
