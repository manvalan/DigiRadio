// uses-cert: stamp-file GOLD E004-25F4-0BE9-F469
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
// uses-cert: stamp GOLD AC33-6180-B504-F463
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
    // uses-cert: stamp GOLD BEC3-1667-70ED-6597
    std::expected<void, DspError> write(
        std::uint16_t /*address*/,
        std::span<const std::uint8_t> /*data*/) override
    {
        return std::unexpected(DspError::Spi);
    }

    /// One cell word.
    // uses-cert: stamp GOLD D704-5D57-F14B-56D3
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
    // uses-cert: stamp GOLD D573-72B6-40A1-187D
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
// uses-cert: stamp GOLD A035-CA5F-25E6-0499
class MeterDelay final : public IDspDelay {
public:
    /// Waits asked, in order.
    std::vector<core::Delay<core::us>> waits;

    /// Not used by the meters.
    // uses-cert: stamp GOLD 1211-22A6-B42A-B979
    void waitMs(std::uint32_t /*milliseconds*/) override {}

    /// Records the wait.
    // uses-cert: stamp GOLD 2CCA-C621-1D78-945E
    void wait(core::Delay<core::us> time) override { waits.push_back(time); }
};

}  // namespace dsp::fakes
