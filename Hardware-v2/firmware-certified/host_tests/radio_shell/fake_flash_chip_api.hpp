// uses-cert: stamp-file GOLD 66AD-8B46-F56C-5B30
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
// uses-cert: stamp GOLD 8102-EBA7-0AD5-E3BD
class FakeFlashChipApi final : public radio_shell::IFlashChipApi {
public:
    /// One read as it reached the chip.
    // uses-cert: stamp GOLD 6C04-CF8B-4591-3D58
    struct Read {
        std::uint32_t address;
        std::size_t size;
    };

    /// Records the read, fills out and returns the scripted code.
    // uses-cert: stamp GOLD 79B1-A78A-121D-D887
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
    // uses-cert: stamp GOLD 0BF0-DA0E-52E8-6812
    void failWith(boot_shell::EspCode code) noexcept { code_ = code; }

    /// Every read asked for, in order.
    // uses-cert: stamp GOLD 646D-2B18-C88E-DF53
    [[nodiscard]] const std::vector<Read>& reads() const noexcept
    {
        return reads_;
    }

private:
    mutable std::vector<Read> reads_;
    boot_shell::EspCode code_ = boot_shell::kEspOk;
};

}  // namespace radio_shell_test
