// uses-cert: stamp-file GOLD 74C1-84CA-D395-821B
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
// uses-cert: stamp GOLD DA94-7B86-966B-4C32
class FakeFlashChipApi final : public radio_shell::IFlashChipApi {
public:
    /// One read as it reached the chip.
    // uses-cert: stamp GOLD E73F-ECFB-847A-7BB8
    struct Read {
        std::uint32_t address;
        std::size_t size;
    };

    /// Records the read, fills out and returns the scripted code.
    // uses-cert: stamp GOLD 9352-2686-B939-4829
    [[nodiscard]] boot_shell::EspCode readChip(
        std::uint32_t address, std::span<std::uint8_t> out) const override
    {
        reads_.push_back({address, out.size()});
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
