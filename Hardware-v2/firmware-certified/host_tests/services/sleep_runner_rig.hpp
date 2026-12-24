// uses-cert: stamp-file GOLD 2468-49E7-6117-D566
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
// uses-cert: stamp GOLD 9878-2511-1D23-4D22
struct RunnerRig : OutputRig {
    svc::SleepDesk desk{board};
    FakeSleepEnd ending{board};
    svc::SleepRunner runner{desk, output, ending};

    /// One tick, that long after the start.
    // uses-cert: stamp GOLD 8139-B173-C156-7DC4
    void tickAt(core::Delay<core::ms> after)
    {
        runner.tick(kStartMs + after);
    }

    /// Asks and ticks, that long after the start.
    // uses-cert: stamp GOLD C8FD-8C9F-5B1C-D2F8
    void askAt(core::Delay<core::ms> after, const svc::SleepRequest& asked)
    {
        static_cast<void>(desk.request(asked));
        tickAt(after);
    }

    /// Where the sleep says it is.
    // uses-cert: stamp GOLD 5B91-F806-E986-250F
    svc::SleepPhase phase() const { return desk.status().phase; }
};

}  // namespace svc_test
