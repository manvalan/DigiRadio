// uses-cert: stamp-file GOLD DC7D-FE64-A398-04A1
/// @file
/// The end of the sleep timer.
#include "composition/sleep_off.hpp"

namespace composition {

// uses-cert: stamp GOLD BCC1-8C81-5F38-0A3E
SleepOff::SleepOff(const SleepOffPorts& ports) noexcept : ports_{ports} {}

// uses-cert: stamp GOLD 6E9F-D2D7-76CA-918C
void SleepOff::sleepEnded(core::Instant<core::ms> now)
{
    ports_.starter.forget();
    // The timer was set over HTTP: that channel may switch off.
    ports_.quiet.begin(
        {power::OffCause::Sleep, commands::Channel::Http}, now);
}

}  // namespace composition
