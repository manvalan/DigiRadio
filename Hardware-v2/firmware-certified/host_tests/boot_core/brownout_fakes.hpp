// uses-cert: stamp-file GOLD C49F-CB9B-6D57-6169
/// @file
/// Fakes of the brownout counter used by the host tests.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/brownout_tally.hpp"

namespace fakes {

/// Brownout counter in RAM, whose reads and writes a test can make fail.
// uses-cert: stamp GOLD 1656-98F8-E061-C0FF
class FakeBrownoutLog final : public boot::IBrownoutLog {
public:
    /// Makes every later read fail.
    // uses-cert: stamp GOLD 3202-3ECE-4429-BFA8
    void failReads() noexcept { readsFail_ = true; }

    /// Makes every later write fail.
    // uses-cert: stamp GOLD 73E9-3D6F-25E1-D45D
    void failWrites() noexcept { writesFail_ = true; }

    /// Sets the count the boot starts with.
    // uses-cert: stamp GOLD 6F21-AFAE-2BEE-546D
    void setCount(std::uint8_t count) noexcept { count_ = count; }

    /// The stored count, or a read failure.
    [[nodiscard]] std::expected<std::uint8_t, boot::HistoryError>
    // uses-cert: stamp GOLD 8917-AB20-1223-99A5
    brownoutCount() const noexcept override
    {
        using Read = std::expected<std::uint8_t, boot::HistoryError>;
        return readsFail_
                   ? Read{std::unexpected(boot::HistoryError::ReadFailed)}
                   : Read{count_};
    }

    /// Stores the count unless writes fail.
    // uses-cert: stamp GOLD 2BC9-48B3-B7DC-A7AD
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
