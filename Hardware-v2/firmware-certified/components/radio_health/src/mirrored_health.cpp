// uses-cert: stamp-file GOLD C934-A05E-7675-4464
/// @file
/// The health of the radio with the outcome of the first copy to U3.

#include "radio_health/mirrored_health.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 3C9C-C096-85B0-F474
MirroredHealth::MirroredHealth(const radio::IMirrorReport& mirror) noexcept
    : mirror_(mirror)
{
}

// uses-cert: stamp GOLD 2865-5E7C-75C1-D067
void MirroredHealth::bind(const radio::IRadioHealthSource& radio) noexcept
{
    radio_.bind(radio);
}

// uses-cert: stamp GOLD 2449-A71F-8BD9-B886
radio::RadioHealth MirroredHealth::health() const
{
    radio::RadioHealth health = radio_.health();
    if (health.images.has_value()) {
        health.images->mirror = mirror_.outcome();
    }
    return health;
}

}  // namespace radio_health
