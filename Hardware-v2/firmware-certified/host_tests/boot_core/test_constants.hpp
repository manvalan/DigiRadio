// uses-cert: stamp-file GOLD AE2C-410B-CCCF-19FC
/// @file
/// Constants used only by the host tests of the boot core.
#pragma once

#include <chrono>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"

namespace boot_test {

/// Two-minute window of the earlier firmware. The product raises any window
/// below the approved minimum, so tests use it to prove that the raise holds.
constexpr core::Delay<core::ms> kLegacyStabilityWindow{120000};

/// Bytes of the sample firmware body sent in an OTA upload.
constexpr std::size_t kSampleBodyBytes = 8;

/// Size of one block of the sample firmware body.
constexpr std::size_t kSampleBlockBytes = 3;

/// Bytes of a body that is shorter than its declared length.
constexpr std::size_t kShortBodyBytes = 5;

/// Bytes of a body that is longer than its declared length.
constexpr std::size_t kLongBodyBytes = 9;

/// Bytes the body reader serves before a read failure.
constexpr std::size_t kBodyFailsAfterBytes = 3;

/// Consecutive health reads checked by the health endpoint test.
constexpr std::size_t kRepeatedHealthReads = 1000;

/// Uptime of the sample board in the health and confirmation tests.
constexpr core::Delay<core::ms> kSampleUptime{700000};

/// Uptime of a board that has run for hours (two hours) without a fault.
constexpr core::Delay<core::ms> kHoursOfUptime{7200000};

/// Length of the safe image on the sample board.
constexpr std::size_t kSafeSlotSample = 1;

/// Rounds of beats and queries the cross-thread heartbeat tests run.
constexpr std::uint32_t kConcurrentRounds = 20000;

/// Confirm periods the cycle runs before the window, in the recheck test.
constexpr std::size_t kRecheckedPeriods = 3;

/// Seconds of the confirm window, one second short of it, and the instant at
/// which the analog domain goes off in the restart test.
constexpr core::Delay<core::s> kOneHour{3600};
constexpr core::Delay<core::ms> kOneHourMs{3600000};
/// Half of the confirm window, in seconds and as an instant, and an instant
/// well past the window.
constexpr core::Delay<core::s> kHalfHour{1800};
constexpr core::Delay<core::ms> kHalfHourMs{1800000};
constexpr core::Delay<core::ms> kTwoHoursMs{7200000};
constexpr core::Delay<core::ms> kJustUnderOneHourMs{3599000};
constexpr core::Delay<core::ms> kAnalogDropMs{3000000};
constexpr core::Delay<core::ms> kAnalogBackMs{3001000};

/// Instant at which a count restarted at kAnalogBackMs completes its hour.
constexpr core::Delay<core::ms> kRestartedHourMs{6601000};

/// One millisecond short of the stable uptime of the guard, the stable
/// uptime, and an instant past it.
constexpr core::Delay<core::ms> kJustUnderStableMs{599999};
constexpr core::Delay<core::ms> kStableMs{600000};
constexpr core::Delay<core::ms> kPastStableMs{601000};

/// The same two instants under a Release consent.
constexpr core::Delay<core::ms> kJustUnderReleaseStableMs{299999};
constexpr core::Delay<core::ms> kReleaseStableMs{300000};

/// Boots in a row the guard tests run through: twice the abnormal limit.
constexpr std::size_t kManyBoots = 6;

/// Time the safe image has to be placed on the flash.
constexpr core::Delay<core::ms> kTenMinutesMs{600000};

/// Hours a board without consent or with a failed check is left running.
constexpr std::int64_t kManyHours = 5;

/// Tasks the Architect wants the heartbeat table to hold.
constexpr std::size_t kExpectedSupervisedTasks = 10;

/// Places of the supervised tasks in the heartbeat table.
constexpr std::size_t kConfirmPlace = 1;
constexpr std::size_t kWifiPlace = 2;
constexpr std::size_t kBlePlace = 3;
constexpr std::size_t kRadioPlace = 4;
constexpr std::size_t kDspPlace = 5;
constexpr std::size_t kBtPlace = 6;
constexpr std::size_t kOutputPlace = 7;
constexpr std::size_t kServicesPlace = 8;
constexpr std::size_t kFsPlace = 9;

/// Heartbeat silence of the approved plan of the services.
constexpr core::Delay<core::ms> kPlannedSilence{10000};

/// Places the Architect gave to the supervised tasks, in the order of the
/// names of boot::TaskId.
constexpr auto kExpectedTaskPlaces =
    std::to_array<std::size_t>({kConfirmPlace, kWifiPlace, kBlePlace,
                                kRadioPlace, kDspPlace, kBtPlace,
                                kOutputPlace, kServicesPlace,
                                kFsPlace});

/// A press that starts too late to complete inside the recovery window.
constexpr core::Delay<core::ms> kLatePress{2500};

/// Last sample of the recovery window, one poll before it closes.
constexpr core::Delay<core::ms> kLastSamplePress{4980};

/// Release of a late press, after the window has closed.
constexpr core::Delay<core::ms> kReleaseAfterWindow{5500};

/// Wait after which that release is confirmed by the debounce.
constexpr core::Delay<core::ms> kReleaseSeen{5520};

/// Longest the sampling of the button may last: window plus hold.
constexpr core::Delay<core::ms> kExpectedSamplingLimit{15000};

/// Window in which a press of BOOT must start.
constexpr core::Delay<core::ms> kExpectedWindow{5000};

/// Time BOOT must stay pressed to pick the safe image (Michele, 23/12).
constexpr core::Delay<core::ms> kExpectedHold{10000};

/// A hold just short of the expected one.
constexpr core::Delay<core::ms> kShortHold{9900};

/// Release of a press that has been held for almost the whole hold.
constexpr core::Delay<core::ms> kEarlyReleaseHold{9000};

/// A press begun after the window has closed.
constexpr core::Delay<core::ms> kPressAfterWindow{7000};

/// Press begun early in the window, let go and begun again.
constexpr core::Delay<core::ms> kFirstPress{500};

/// Release of that first press.
constexpr core::Delay<core::ms> kFirstRelease{4000};

/// Second press, still inside the window.
constexpr core::Delay<core::ms> kSecondPress{4500};

/// Hold that is short alone and long enough only if added to the first press.
constexpr core::Delay<core::ms> kPartialHold{8000};

/// Wait after which a hold begun by the second press is complete.
constexpr core::Delay<core::ms> kSecondPressCompleted{14500};

/// Confirmations raced against the consent route, one fresh cycle each.
constexpr std::size_t kRaceRounds = 20;

/// One minute into the trial, well before the short window.
constexpr core::Delay<core::ms> kOneMinuteMs{60000};

/// Pause of the confirmation, wide enough for a withdrawal to slip in.
constexpr std::chrono::milliseconds kRaceWindow{5};

/// Pause between two requests of the consent route, so that the cycle also
/// gets the progress.
constexpr std::chrono::microseconds kRacePostPause{100};

/// Byte that fills the digest of the image the fake board runs.
constexpr std::uint8_t kRunningImageByte = 0xA5;
/// Version of a release image: a released verdict shortens its window.
constexpr std::string_view kCleanVersionText = "v1.2.0";
/// Version of a test image: it always waits the hour.
constexpr std::string_view kTestVersionText = "v1.2.0-sim";

/// Byte that fills the ELF digest of that image, a different one.
constexpr std::uint8_t kElfImageByte = 0x3C;
/// One step of a long run without network.
constexpr core::Delay<core::ms> kOneMinute{60000};

/// How long a board without network is watched.
constexpr core::Delay<core::ms> kQuarterOfAnHour{900000};

/// A BLE stack that has failed far too often to count as retried.
constexpr std::uint32_t kManyBleFailures = 100;

/// Shortest and longest passphrase of the access point of the board.
constexpr std::size_t kExpectedApSecretMinBytes = 12;
constexpr std::size_t kExpectedApSecretMaxBytes = 63;

/// Delay the Architect set before a board with no way in leaves for safe.
constexpr core::Delay<core::ms> kExpectedNoAccessDelay{120000};

/// Longest wait for a thread that takes the free progress: it only ends the
/// wait when the progress is held, so it is far above any load of the host.
constexpr std::chrono::milliseconds kProgressProbeWait{2000};

/// How long a link must hold before its network is copied.
constexpr core::Delay<core::ms> kExpectedSettle{30000};

/// Longest network name the safe image takes.
constexpr std::size_t kLongestSafeSsid = 31;

/// Shortest and longest password the safe image takes.
constexpr std::size_t kShortestSafePass = 8;
constexpr std::size_t kLongestSafePass = 63;

/// An instant before the settle time is over.
constexpr core::Delay<core::ms> kBeforeSettle{20000};

/// Drops and returns of the link after a failed write.
constexpr int kDrops = 10;

/// Ticks of a link that stays up.
constexpr int kManyTicks = 1000;

/// A weak signal of a saved network.
constexpr core::Level<core::dBm> kHeardWeak{-80};

/// A strong signal of a saved network.
constexpr core::Level<core::dBm> kHeardStrong{-50};

/// Step of a simulation that ticks the application once a second.
constexpr core::Delay<core::ms> kOneSecondStep{1000};

/// Reason codes of the driver for a refused password: MIC, four way
/// handshake, authentication and handshake timeout.
constexpr auto kRefusedReasons =
    std::to_array<std::uint8_t>({14, 15, 202, 204});

/// Reason code of a network not found.
constexpr std::uint8_t kNotFoundReason = 201;

/// Reason code of a lost beacon.
constexpr std::uint8_t kBeaconLostReason = 200;

/// Instant of a first confirm tick, which starts the count of a retry.
constexpr core::Delay<core::ms> kFailureSeenMs{1000};

/// One millisecond short of the first retry, and the first retry, counted
/// from the instant of the failure.
constexpr core::Delay<core::ms> kJustUnderRetryMs{4999};
constexpr core::Delay<core::ms> kRetryDueMs{5000};

/// Waits between the retries: doubling from 5 s, never past 300 s.
constexpr auto kRetryWaits = std::to_array<core::Delay<core::ms>>({
    core::Delay<core::ms>{5000},
    core::Delay<core::ms>{10000},
    core::Delay<core::ms>{20000},
    core::Delay<core::ms>{40000},
    core::Delay<core::ms>{80000},
    core::Delay<core::ms>{160000},
    core::Delay<core::ms>{300000},
    core::Delay<core::ms>{300000},
});

/// Largest count of failed starts, and more failures than it holds.
constexpr std::uint16_t kFullAttempts = 65535;
constexpr std::size_t kFailuresPastFull = 65540;

/// Starts of the stack made by the boot and two retries.
constexpr std::size_t kStartsAfterTwoRetries = 3;

/// Ticks, one a second, of half an hour.
constexpr std::size_t kHalfHourTicks = 1800;

/// Ticks of a quarter of an hour, past the stable boot, and of more than the
/// hour of the analog window.
constexpr std::size_t kQuarterHourTicks = 900;
constexpr std::size_t kPastTheHourTicks = 3700;

/// Shares of the health body for the card and the app members, together, and
/// the whole body.
constexpr std::size_t kCardAndAppBytes = 960;
constexpr std::size_t kHealthBodyBytes = 9080;

/// The limit of the body when the sections were thirteen: the longest body
/// of fourteen measured by the tests no longer fits it.
constexpr std::size_t kThirteenSectionsBodyBytes = 8500;

/// A count of failed starts shown by a card.
constexpr std::uint16_t kShownAttempts = 3;

}  // namespace boot_test
