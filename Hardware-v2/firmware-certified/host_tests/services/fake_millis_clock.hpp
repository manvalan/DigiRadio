// uses-cert: stamp-file GOLD A589-6BA7-F6DF-9B2C
/// @file
/// A millisecond clock the test sets.
#pragma once

#include <cstdint>

#include "svc/millis_clock.hpp"

namespace svc_test {

/// Answers the time it was given.
// uses-cert: stamp GOLD CD6C-8CE7-5AEC-E345
class FakeMillisClock final : public svc::IMillisClock {
public:
    /// Sets the time answered from now on.
    // uses-cert: stamp GOLD 056B-7246-3140-60F1
    void set(std::uint32_t nowMs) { nowMs_ = nowMs; }

    /// The time set by the test.
    // uses-cert: stamp GOLD 44CF-EBFF-E8CE-BCFD
    [[nodiscard]] std::uint32_t nowMs() const override { return nowMs_; }

private:
    std::uint32_t nowMs_{0};
};

}  // namespace svc_test
