// uses-cert: stamp-file GOLD D801-78BB-0ABC-AA3C
/// @file
/// The rigs of the idle switch-off tests, with and without the installer.
#pragma once

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "composition/idle_off_keeper.hpp"
#include "idle_test_constants.hpp"
#include "listen_rig.hpp"
#include "power/power_status_cell.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "recovery_shell/install_lock.hpp"
#include "svc/station_constants.hpp"

namespace idle_test {

using listen_test::kSettled;
using listen_test::ListenRig;
using power::AnalogState;
using power::OffCause;

using Ms = core::Delay<core::ms>;
using Calls = std::vector<std::string>;

/// The station of these tests.
inline const svc::TuneTarget kStation{svc::kFmMin};

/// The listening rig with the idle keeper on top.
// uses-cert: stamp GOLD DAA1-38EF-C654-9A5C
struct IdleRig : ListenRig {
    /// The speaker.
    listen_test::SetSpeaker speaker{};
    /// The charger readings.
    power::PowerStatusCell supply{};
    /// The update state.
    composition_test::FakeOtaState update{};
    /// The idle switch-off.
    composition::IdleOffKeeper keeper{
        {control, speaker, ledger, supply, domain.battery, update,
         power::IdleOffRule::Enabled},
        quiet};
};

/// Says where the charger is fed from.
// uses-cert: stamp GOLD A0A5-C7D9-B8D5-834D
inline void feed(IdleRig& rig, power::InputSource source)
{
    power::PowerStatus status{};
    status.reading = power::ChargerReading{.status = {}};
    status.reading->status.source = source;
    rig.supply.onRound(status, power::ChargeDecision{});
}

/// A radio playing, its preference stored, on battery.
// uses-cert: stamp GOLD 894C-0087-7F27-3A22
inline void playing(IdleRig& rig)
{
    rig.control.log = &rig.log;
    feed(rig, power::InputSource::None);
    ASSERT_TRUE(rig.play(kStation));
    rig.starter.tick(kSettled);
    ASSERT_TRUE(rig.listening());
}

/// The state of the domain at this time.
// uses-cert: stamp GOLD F5CE-56B0-0DC3-2EC9
inline AnalogState domainAt(IdleRig& rig, core::Instant<core::ms> now)
{
    return rig.control.state(now).state;
}

/// One round of the keeper and of the sequence.
// uses-cert: stamp GOLD CE41-8F32-8CE0-F801
inline void round(IdleRig& rig, Ms time)
{
    const core::Instant<core::ms> now{time};
    rig.quiet.tick(now);
    rig.keeper.tick(now);
}

/// Times the calls hold this one.
// uses-cert: stamp GOLD B7EB-ABC2-6319-63C3
inline int count(const Calls& calls, const std::string& call)
{
    return static_cast<int>(std::ranges::count(calls, call));
}

/// The listening rig with the keeper reading the real busy flash.
// uses-cert: stamp GOLD ACDB-B7B3-FFD8-429D
struct InstallIdleRig : IdleRig {
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{domain.power.gate, claim};
    recovery_shell::FlashBusyState busy{update, claim};
    /// The keeper the board wires, with the rule on.
    composition::IdleOffKeeper busyKeeper{
        {control, speaker, ledger, supply, domain.battery, busy,
         power::IdleOffRule::Enabled},
        quiet};

    /// When the latest single round ran.
    Ms clock{0};

    /// One round, kRound after the latest single one.
    // uses-cert: stamp GOLD 194C-18DF-979D-37E4
    void nextRound()
    {
        clock = clock + kRound;
        rounds(clock, clock);
    }

    /// Rounds of the busy keeper and of the sequence, both ends included.
    // uses-cert: stamp GOLD 3EE9-16EB-6F86-9D04
    void rounds(Ms from, Ms to)
    {
        for (Ms time = from; time <= to; time = time + kRound) {
            quiet.tick(core::Instant<core::ms>{time});
            busyKeeper.tick(core::Instant<core::ms>{time});
        }
    }
};

}  // namespace idle_test
