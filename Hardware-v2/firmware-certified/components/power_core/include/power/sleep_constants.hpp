// uses-cert: stamp-file GOLD 0ADE-8157-1EA6-D2D2
/// @file
/// Times of the light sleep asked by the long press (tasto-lungo-sonno.md).
#pragma once

#include <cstdint>

#include "boot/boot_constants.hpp"
#include "core/quantity.hpp"
#include "core/units.hpp"
#include "power/listening_constants.hpp"
#include "power/power_constants.hpp"
#include "power/power_thresholds_constants.hpp"

namespace power {

/// How long before an alarm the radio wakes, so that the restart, the
/// start of the alarm, a valid time and the download of the DSP fit
/// before it rings. Provisional: it is fixed by a measure (condition 3 of
/// the Architetto); the wake for an alarm is composed off until then.
constexpr core::Delay<core::s> kAlarmWakeLead{60};

/// On the battery the radio wakes this often to read the cell again: the
/// gauge does not alert at the critical charge (agreement with A).
constexpr core::Delay<core::s> kSleepBatteryRecheck{1800};

/// How long the health says the radio goes to sleep before Wi-Fi and BLE
/// stop.
constexpr core::Delay<core::ms> kSleepAnnounce{2000};

/// How long the ordered switch-off may take before the sleep gives up: the
/// mute, kQuietSettle and the cut of the supplies.
constexpr core::Delay<core::ms> kSleepCutWait{3000};

/// After a wake by PWR_ALERT or by the recheck, the radio stays up this
/// long, so that the latch of the battery holds a fresh state: the hold of
/// a critical battery and one more round of the power task (A).
constexpr core::Delay<core::ms> kSleepRecheckWait = kBatteryHold + kPowerPoll;

/// How long the owner of BLE may take to stop it: two periods of its task
/// and the stop of the stack (B; provisional until his plan fixes it).
constexpr core::Delay<core::ms> kBlePauseWait{2500};

/// How long the owner of the network may take to stop Wi-Fi and the setup
/// access point (provisional until B's plan fixes it).
constexpr core::Delay<core::ms> kNetworkPauseWait{1500};

/// How often a requested pause is looked at.
constexpr core::Delay<core::ms> kPausePoll{100};

/// Marks the kept reason of the return as written by this firmware: any
/// other word in the retained memory is no reason at all.
constexpr std::uint32_t kSleepRetainedMagic = 0x534C5052;

/// The declared longest time from the end of the switch-off to the sleep.
constexpr core::Delay<core::ms> kSleepPrepareLimit{4000};

static_assert(kBlePauseWait + kNetworkPauseWait <= kSleepPrepareLimit,
              "both pauses fit in the declared time of the prepare");

static_assert(kSleepPrepareLimit < boot::kHeartbeatTimeout,
              "the prepare never starves the heartbeat of the loop");

static_assert(kQuietSettle < kSleepCutWait,
              "the switch-off has time to cut the supplies");

static_assert(kAlarmWakeLead < kSleepBatteryRecheck,
              "the recheck never comes before the lead of an alarm");

}  // namespace power
