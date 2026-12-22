// uses-cert: stamp-file GOLD EA51-ED13-CDFD-61C3
/// @file
/// A millisecond clock the test sets.
#pragma once

#include <cstdint>

#include "svc/millis_clock.hpp"

namespace svc_test {

/// Answers the time it was given.
// uses-cert: stamp GOLD B8D7-E4B0-5069-DC2A
class FakeMillisClock final : public svc::IMillisClock {
public:
    /// Sets the time answered from now on.
    // uses-cert: stamp GOLD D224-2723-D247-C1B1
    void set(core::Instant<core::ms> now) { now_ = now; }

    /// The time set by the test.
    // uses-cert: stamp GOLD 06EF-0CC0-A3FF-700E
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return now_;
    }

private:
    core::Instant<core::ms> now_{core::Delay<core::ms>{0}};
};

}  // namespace svc_test
