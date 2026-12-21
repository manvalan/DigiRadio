// uses-cert: stamp-file GOLD 23B5-A02A-8915-26B0
/// @file
/// How much of the radio health a reader can take.
#pragma once

#include <cstdint>

namespace radio_health {

/// Level of the "radio" member.
enum class RadioDetail : std::uint8_t {
    /// Everything, for the web health route.
    Full,
    /// Band, boot, error and store state, for the maintenance BLE: the whole
    /// card must fit one attribute of 512 bytes with the security 2 tag.
    Brief,
};

}  // namespace radio_health
