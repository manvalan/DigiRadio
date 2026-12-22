// uses-cert: stamp-file GOLD D3A3-C35B-470F-1FFE
/// @file
/// Test doubles around the slideshow.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "radio/dab_time_source.hpp"
#include "radio/slide_intake.hpp"
#include "radio/ticker.hpp"

namespace radio_test {

/// Keeps what it is given.
// uses-cert: stamp GOLD 3292-53F8-8577-2DB4
class FakeSlideIntake final : public radio::SlideIntake {
public:
    /// Keeps a copy.
    // uses-cert: stamp GOLD B23E-56DD-8BCE-A54D
    void accept(std::span<const std::byte> group) override
    {
        groups.emplace_back(group.begin(), group.end());
    }

    /// Counts it.
    // uses-cert: stamp GOLD F7BE-824E-4664-5540
    void reset() noexcept override { ++resets; }

    /// Every group taken.
    std::vector<std::vector<std::byte>> groups;
    /// How often the service changed.
    int resets{0};
};

/// Counts the ticks.
// uses-cert: stamp GOLD 8AE7-8956-2282-204A
class FakeTicker final : public radio::ITicker {
public:
    /// Counts it.
    // uses-cert: stamp GOLD D2B8-CB77-9DAA-B228
    void tick() override { ++ticks; }

    /// How often it was asked.
    int ticks{0};
};

/// A DAB time the test sets.
// uses-cert: stamp GOLD 0B50-AADB-7DE2-3F6E
class FakeDabTime final : public radio::IDabTimeSource {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 8CDC-6044-5281-EB2C
    [[nodiscard]] std::optional<radio::DabTimeReading> latestTime()
        const override
    {
        return reading;
    }

    /// Nothing until set.
    std::optional<radio::DabTimeReading> reading{};
};

}  // namespace radio_test
