// uses-cert: stamp-file GOLD 2652-B484-1801-2A1E
/// @file
/// A millisecond clock the test sets.
#pragma once

#include <cstdint>

#include "svc/millis_clock.hpp"

namespace svc_test {

/// Answers the time it was given.
// uses-cert: stamp GOLD F457-8CC8-A34B-5132
class FakeMillisClock final : public svc::IMillisClock {
public:
    /// Sets the time answered from now on.
    // uses-cert: stamp GOLD 0DA2-48B1-A497-765E
    void set(core::Instant<core::ms> now) { now_ = now; }

    /// The time set by the test.
    // uses-cert: stamp GOLD 7159-11DF-0566-EEBF
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return now_;
    }

private:
    core::Instant<core::ms> now_{core::Delay<core::ms>{0}};
};

}  // namespace svc_test
