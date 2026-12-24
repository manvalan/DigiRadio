// uses-cert: stamp-file GOLD F702-C893-5F5A-8F82
/// @file
/// Fakes of the brownout counter used by the host tests.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/brownout_tally.hpp"

namespace fakes {

/// Brownout counter in RAM, whose reads and writes a test can make fail.
// uses-cert: stamp GOLD C04D-F668-39D3-A0BE
class FakeBrownoutLog final : public boot::IBrownoutLog {
public:
    /// Makes every later read fail.
    // uses-cert: stamp GOLD 103B-2187-9213-F533
    void failReads() noexcept { readsFail_ = true; }

    /// Makes every later write fail.
    // uses-cert: stamp GOLD 064C-A83D-768B-633C
    void failWrites() noexcept { writesFail_ = true; }

    /// Sets the count the boot starts with.
    // uses-cert: stamp GOLD 9A3C-D523-2643-01ED
    void setCount(std::uint8_t count) noexcept { count_ = count; }

    /// The stored count, or a read failure.
    [[nodiscard]] std::expected<std::uint8_t, boot::HistoryError>
    // uses-cert: stamp GOLD B7E2-BDEF-69F0-45EB
    brownoutCount() const noexcept override
    {
        using Read = std::expected<std::uint8_t, boot::HistoryError>;
        return readsFail_
                   ? Read{std::unexpected(boot::HistoryError::ReadFailed)}
                   : Read{count_};
    }

    /// Stores the count unless writes fail.
    // uses-cert: stamp GOLD 6523-EEEC-023E-E51E
    [[nodiscard]] std::expected<void, boot::HistoryError> storeBrownoutCount(
        std::uint8_t count) noexcept override
    {
        if (!writesFail_) {
            count_ = count;
            return {};
        }
        return std::unexpected(boot::HistoryError::WriteFailed);
    }

private:
    std::uint8_t count_ = 0;
    bool readsFail_ = false;
    bool writesFail_ = false;
};

}  // namespace fakes
