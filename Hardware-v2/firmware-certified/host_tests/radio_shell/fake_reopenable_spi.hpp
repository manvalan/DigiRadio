// uses-cert: stamp-file GOLD 2AC0-D725-99BE-4E1E
/// @file
/// Test double of the SPI bus that can be set up again.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "radio_shell/epoch_spi_device.hpp"

namespace radio_shell_test {

/// A bus whose chip answers all ones, as a dead one does.
// uses-cert: stamp GOLD B932-0BDF-0AA2-B815
class FakeReopenableSpi final : public radio_shell::IReopenableSpi {
public:
    /// Counts an opening, unless a failure is set.
    // uses-cert: stamp GOLD 40B1-7469-20C3-9954
    [[nodiscard]] platform::PlatformStatus reopen() override
    {
        if (fault) {
            return std::unexpected(*fault);
        }
        ++reopened;
        return {};
    }

    /// Counts the frame and answers all ones.
    // uses-cert: stamp GOLD F4AC-467C-9729-EEA6
    [[nodiscard]] platform::PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        static_cast<void>(out);
        noteFrame();
        std::ranges::fill(in, static_cast<std::uint8_t>(~0U));
        return in.size();
    }

    /// Openings that worked.
    std::size_t reopened = 0;
    /// Frames moved.
    std::size_t transfers = 0;
    /// Failure of every opening while set.
    std::optional<platform::PlatformError> fault;

private:
    /// Counts one frame.
    // uses-cert: stamp GOLD 6AC9-7F24-D1F3-CF62
    void noteFrame() noexcept { ++transfers; }
};

}  // namespace radio_shell_test
