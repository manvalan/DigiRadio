// uses-cert: stamp-file GOLD D667-AD55-36CF-7724
/// @file
/// The health of a radio that is built after its readers.

#include "radio_health/radio_health_bridge.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 0548-C2BF-6B6A-C76A
void RadioHealthBridge::bind(const radio::IRadioHealthSource& source) noexcept
{
    source_.store(&source);
}

// uses-cert: stamp GOLD 74F0-DB83-0F81-6E64
radio::RadioHealth RadioHealthBridge::health() const
{
    const radio::IRadioHealthSource* source = source_.load();
    return source == nullptr ? radio::RadioHealth{} : source->health();
}

}  // namespace radio_health
