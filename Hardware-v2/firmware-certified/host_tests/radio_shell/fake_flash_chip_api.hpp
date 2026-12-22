// uses-cert: stamp-file GOLD 1830-7029-9C9A-7032
/// @file
/// Test double of the flash chip seam.
#pragma once

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "radio_shell/flash_chip_api.hpp"

namespace radio_shell_test {

/// Chip that records each read and fills the bytes with one value.
// uses-cert: stamp GOLD 2429-326F-356B-1AEC
class FakeFlashChipApi final : public radio_shell::IFlashChipApi {
public:
    /// One read as it reached the chip.
    // uses-cert: stamp GOLD E73F-ECFB-847A-7BB8
    struct Read {
        std::uint32_t address;
        std::size_t size;
    };

    /// Records the read, fills out and returns the scripted code.
    // uses-cert: stamp GOLD 04B5-AAA5-EF16-EE2D
    [[nodiscard]] boot_shell::EspCode readChip(
        core::FlashOffset address,
        std::span<std::uint8_t> out) const override
    {
        reads_.push_back(
            {static_cast<std::uint32_t>(address.fromOrigin().value()),
             out.size()});
        std::ranges::fill(out, std::uint8_t{1});
        return code_;
    }

    /// Makes every later read return the given code.
    // uses-cert: stamp GOLD D3AB-91C3-FCCD-2BFD
    void failWith(boot_shell::EspCode code) noexcept { code_ = code; }

    /// Every read asked for, in order.
    // uses-cert: stamp GOLD 33DE-3D06-7FB8-6950
    [[nodiscard]] const std::vector<Read>& reads() const noexcept
    {
        return reads_;
    }

private:
    mutable std::vector<Read> reads_;
    boot_shell::EspCode code_ = boot_shell::kEspOk;
};

}  // namespace radio_shell_test
