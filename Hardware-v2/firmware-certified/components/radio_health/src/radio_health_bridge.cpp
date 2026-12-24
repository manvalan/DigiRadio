// uses-cert: stamp-file GOLD D1A3-F156-E162-BBC1
/// @file
/// The health of a radio that is built after its readers.

#include "radio_health/radio_health_bridge.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 745C-5D47-8D4C-1DC5
void RadioHealthBridge::bind(const radio::IRadioHealthSource& source) noexcept
{
    source_.store(&source);
}

// uses-cert: stamp GOLD 83B1-EC4E-2798-11FD
radio::RadioHealth RadioHealthBridge::health() const
{
    const radio::IRadioHealthSource* source = source_.load();
    return source == nullptr ? radio::RadioHealth{} : source->health();
}

}  // namespace radio_health
