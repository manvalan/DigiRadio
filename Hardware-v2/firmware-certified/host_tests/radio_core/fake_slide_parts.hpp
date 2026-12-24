// uses-cert: stamp-file GOLD 5FE1-72BB-8F02-4A9B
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
// uses-cert: stamp GOLD 4009-B0CC-161C-947F
class FakeSlideIntake final : public radio::SlideIntake {
public:
    /// Keeps a copy.
    // uses-cert: stamp GOLD B5E5-0CB2-54CF-924F
    void accept(std::span<const std::byte> group) override
    {
        groups.emplace_back(group.begin(), group.end());
    }

    /// Counts it.
    // uses-cert: stamp GOLD BD28-4C30-DF0F-1D1E
    void reset() noexcept override { ++resets; }

    /// Every group taken.
    std::vector<std::vector<std::byte>> groups;
    /// How often the service changed.
    int resets{0};
};

/// Counts the ticks.
// uses-cert: stamp GOLD C45D-5D2E-1B37-D9B2
class FakeTicker final : public radio::ITicker {
public:
    /// Counts it.
    // uses-cert: stamp GOLD 56DC-C5E1-80BC-E2F8
    void tick() override { ++ticks; }

    /// How often it was asked.
    int ticks{0};
};

/// A DAB time the test sets.
// uses-cert: stamp GOLD 870C-393D-AA8E-CC49
class FakeDabTime final : public radio::IDabTimeSource {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 226B-0BE3-4D65-1F54
    [[nodiscard]] std::optional<radio::DabTimeReading> latestTime()
        const override
    {
        return reading;
    }

    /// Nothing until set.
    std::optional<radio::DabTimeReading> reading{};
};

}  // namespace radio_test
