// uses-cert: stamp-file GOLD 27A8-8A1F-EE7D-8835
/// @file
/// A sleep runner on the fake output, driven tick by tick.
#pragma once

#include "sleep_fakes.hpp"
#include "svc/sleep_desk.hpp"
#include "svc/sleep_runner.hpp"

namespace svc_test {

/// The volume set back to the choice of the listener.
constexpr Command kRestore{Order::Volume, kQuietChoice};

/// Runner, desk and output; instants are counted from kStartMs.
// uses-cert: stamp GOLD 1FE0-39C7-93BE-ABA8
struct RunnerRig : OutputRig {
    svc::SleepDesk desk{board};
    FakeSleepEnd ending{board};
    svc::SleepRunner runner{desk, output, ending};

    /// One tick, that long after the start.
    // uses-cert: stamp GOLD C9C3-987F-5A9A-E64D
    void tickAt(core::Delay<core::ms> after)
    {
        runner.tick(kStartMs + after);
    }

    /// Asks and ticks, that long after the start.
    // uses-cert: stamp GOLD 1547-44C1-3A82-31B6
    void askAt(core::Delay<core::ms> after, const svc::SleepRequest& asked)
    {
        static_cast<void>(desk.request(asked));
        tickAt(after);
    }

    /// Where the sleep says it is.
    // uses-cert: stamp GOLD 25AF-8EBC-4A05-9D3C
    svc::SleepPhase phase() const { return desk.status().phase; }
};

}  // namespace svc_test
