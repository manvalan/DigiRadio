// uses-cert: stamp-file GOLD 0E5E-A3F6-5CA1-F47A
/// @file
/// Fakes of the bus and the delay for the meters.
#pragma once

#include <chrono>
#include <cstdint>
#include <deque>
#include <expected>
#include <span>
#include <vector>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/safeload.hpp"

namespace dsp::fakes {

/// Gives the queued words to successive reads; records the addresses.
/// Without a queued word it reads the steady one, or fails.
// uses-cert: stamp GOLD ACD0-16B6-D638-A316
class MeterBus final : public IAdauBus {
public:
    /// Words read first.
    std::deque<std::int32_t> words;
    /// Word read once the queue is empty.
    std::int32_t steady = 0;
    /// Addresses read, in order.
    std::vector<std::uint16_t> addresses;
    /// True to fail every transfer.
    bool broken = false;

    /// Never written by the meters.
    // uses-cert: stamp GOLD 7C69-D74A-4028-F749
    std::expected<void, DspError> write(
        std::uint16_t /*address*/,
        std::span<const std::uint8_t> /*data*/) override
    {
        return std::unexpected(DspError::Spi);
    }

    /// One cell word.
    // uses-cert: stamp GOLD 1A9D-65CF-F2EA-BD39
    std::expected<void, DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) override
    {
        if (broken) {
            return std::unexpected(DspError::Spi);
        }
        addresses.push_back(address);
        const auto bytes = cellBytes(next());
        std::copy(bytes.begin(), bytes.end(), out.begin());
        return {};
    }

private:
    // uses-cert: stamp GOLD A8A1-CBA5-F133-70CA
    std::int32_t next()
    {
        if (words.empty()) {
            return steady;
        }
        const std::int32_t word = words.front();
        words.pop_front();
        return word;
    }
};

/// Records the short waits.
// uses-cert: stamp GOLD A50C-D23D-F6D0-0633
class MeterDelay final : public IDspDelay {
public:
    /// Waits asked, in order.
    std::vector<core::Delay<core::us>> waits;

    /// Not used by the meters.
    // uses-cert: stamp GOLD 89C3-150C-9FF1-7D38
    void waitMs(std::uint32_t /*milliseconds*/) override {}

    /// Records the wait.
    // uses-cert: stamp GOLD 813A-0A05-E6B2-94B9
    void wait(core::Delay<core::us> time) override { waits.push_back(time); }
};

}  // namespace dsp::fakes
