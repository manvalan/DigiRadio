// uses-cert: stamp-file GOLD 41D5-F220-94A6-0D6A
/// @file
/// Order of the prepare and the way back of the light sleep.
#include "composition/pausing_sleep_port.hpp"

namespace composition {

// uses-cert: stamp GOLD C90A-4FB2-22E4-84C9
PausingSleepPort::PausingSleepPort(const PausingSleepParts& parts) noexcept
    : parts_{parts}
{
}

// uses-cert: stamp GOLD 9DA1-79E2-CAA7-4424
platform::PlatformStatus PausingSleepPort::prepare()
{
    return {};
}

// uses-cert: stamp GOLD 75EE-63AC-8B64-1FA7
platform::WakeCause PausingSleepPort::sleep(
    const platform::SleepRequest& request)
{
    return parts_.chip.sleep(request);
}

// uses-cert: stamp GOLD 7ECD-480E-22C7-A403
platform::PlatformStatus PausingSleepPort::resume()
{
    return {};
}

// uses-cert: stamp GOLD 2D56-85E0-87CB-5972
void PausingSleepPort::restart()
{
}

// uses-cert: stamp GOLD 94A5-9A14-E2BD-CD28
platform::PlatformStatus PausingSleepPort::pause(
    platform::IRadioPause& stack, core::Delay<core::ms> wait)
{
    static_cast<void>(stack);
    static_cast<void>(wait);
    return {};
}

// uses-cert: stamp GOLD BAFD-62C0-3C57-BF35
void PausingSleepPort::comeBack()
{
}

}  // namespace composition
