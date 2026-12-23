// uses-cert: stamp-file GOLD 61E7-8B7D-3B24-535A
/// @file
/// Network name of the access point.
#pragma once

#include <array>
#include <string_view>

#include "core/ids.hpp"
#include "setup_ap/setup_ap_constants.hpp"

namespace setup_ap {

/// "DigiRadio-XXXX", XXXX being the last two bytes of the board address in
/// hexadecimal, as in the BLE maintenance name. Always a valid name.
// uses-cert: stamp GOLD E8C5-756E-3038-2D2E
class ApSsid {
public:
    /// The name of the board with this address.
    [[nodiscard]] static ApSsid forBoard(
        const core::MacAddress& mac) noexcept;

    /// The name; it lives as long as this object.
    [[nodiscard]] std::string_view text() const noexcept;

private:
    ApSsid() noexcept = default;

    std::array<char, kApSsidChars> text_{};
};

}  // namespace setup_ap
