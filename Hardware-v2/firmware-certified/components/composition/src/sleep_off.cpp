// uses-cert: stamp-file GOLD D39F-1A6C-3685-1E46
/// @file
/// The end of the sleep timer.
#include "composition/sleep_off.hpp"

namespace composition {

// uses-cert: stamp GOLD F859-6443-572B-E780
SleepOff::SleepOff(const SleepOffPorts& ports) noexcept : ports_{ports} {}

// uses-cert: stamp GOLD 76B9-0648-E113-4B24
void SleepOff::sleepEnded(core::Instant<core::ms> now)
{
    ports_.starter.forget();
    // The timer was set over HTTP: that channel may switch off.
    ports_.quiet.begin(
        {power::OffCause::Sleep, commands::Channel::Http}, now);
}

}  // namespace composition
