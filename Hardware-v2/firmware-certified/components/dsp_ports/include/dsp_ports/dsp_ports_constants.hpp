// uses-cert: stamp-file GOLD 3958-A1FF-E279-B84C
/// @file
/// Waits and fixed audio settings of the DSP adapters. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <chrono>
#include <string_view>

#include "api/api_constants.hpp"
#include "boot/boot_constants.hpp"
#include "core/quantity.hpp"

namespace dsp_ports {

/// Longest wait of a mute or unmute command of a change of source.
constexpr std::chrono::milliseconds kSwitchCommandTimeout{250};

/// Longest wait of the route command, the one that crosses the inputs. Worst
/// case measured on the host bench (crossfade_timing_tests): the longest
/// cross, from a +12 dB input to a muted +12 dB one, failing on any of its
/// transfers and brought back in the same steps of 3 dB, is 366 ms of waits
/// and transfers; the gate and duck of a beep left add 4 ms; the tick that
/// takes the command, 50 ms: 420 ms. A cross that must first settle an older
/// failed repair and then fails too takes about 550 ms: the DSP task ends it
/// all the same, and the waiter, told of a failed route either way, has given
/// up before.
constexpr std::chrono::milliseconds kRouteCommandTimeout{430};

/// Longest wait for the answer to a change of the sound: a few ticks of the
/// task, its writes included.
constexpr std::chrono::milliseconds kSoundCommandTimeout{180};

/// Longest wait for a change of strips or of scene. Worst case measured on
/// the host bench (command_timing_tests): every strip from closed and muted
/// to +12 dB, failing on any transfer and written back, with the switch of
/// the optical power and the tick that takes the command: 634 ms.
constexpr std::chrono::milliseconds kSceneCommandTimeout{700};

/// Longest wait for a change of curve, from the equalizer or from the bands
/// of the profile (command_timing_tests): ten stages loaded and read back,
/// the cross of the banks and, failing, the way back, with the tick that
/// takes the command: 177 ms on the bench. A board takes longer than the
/// bench says, by an amount not measured: 700 ms is provisional until the
/// longest command time is read on a board.
constexpr std::chrono::milliseconds kCurveCommandTimeout{700};

/// Second wait of a curve of the equalizer, after kCurveCommandTimeout, for
/// a command the task had already taken: the published sound is looked at
/// until it holds the curve. A curve can take about 1 s on the board and the
/// tick up to 50 ms; with the first wait this allows 1200 ms.
constexpr std::chrono::milliseconds kCurveConfirmTimeout{500};

/// The same second wait for the bands of the profile, in a request that keeps
/// the source: it takes the time of the route that request does not send.
/// With the first wait it allows 1130 ms.
constexpr std::chrono::milliseconds kProfileSameSourceConfirmTimeout{430};

/// No second wait: a request that changes the source has no time left for
/// one, so a curve that answers late fails it.
constexpr std::chrono::milliseconds kNoConfirmTimeout{0};

/// Longest the DSP port may wait in all for a request of the audio profile:
/// it leaves 70 ms of the reply time of the port. It does not bound what
/// the source selector adds when the request also changes the source: those
/// sums are fixed by the tests of the whole path.
constexpr std::chrono::milliseconds kProfileApplyBound{1930};
static_assert(kProfileApplyBound
                  < std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "a profile must answer within the reply time of the port");

/// How often the published state is looked at in a second wait.
constexpr std::chrono::milliseconds kConfirmPoll{10};

/// Longest wait for a correction (command_timing_tests): the mute, eight
/// stages and, failing, the old correction again, with the tick that takes
/// the command: 123 ms.
constexpr std::chrono::milliseconds kCorrectionCommandTimeout{200};

/// No command of the DSP task may hold it for half of the time after which a
/// silent task is restarted; it takes one command in each tick.
static_assert(kSceneCommandTimeout
                  < std::chrono::milliseconds{
                        boot::kHeartbeatTimeout.value()} / 2
              && kCurveCommandTimeout <= kSceneCommandTimeout
              && kCorrectionCommandTimeout <= kSceneCommandTimeout,
              "a mixer command must leave the heartbeat in time");

/// Most commands of each kind in one change of the mixer: a trim for each
/// input, the mute of the source, the volume and the output mute.
constexpr int kMixerTrimCommands = 3;
constexpr int kMixerSourceMuteCommands = 1;
constexpr int kMixerVolumeCommands = 1;
constexpr int kMixerOutputMuteCommands = 1;

/// Time the source selector allows the profile sink: it waits with its own
/// mutex held.
constexpr std::chrono::milliseconds kProfileReplyBound{400};

/// Longest wait for the one command that writes a profile: a tick of the
/// task (50 ms) and at most fourteen safeloads. It ends 20 ms before
/// kProfileReplyBound, for a waiter that wakes late.
constexpr std::chrono::milliseconds kProfileCommandTimeout{380};

/// Calibration of the inputs Radio, Bluetooth and Esp32, in the order of
/// dsp::TrimInput: what the level of a source is relative to. The program
/// ships every trim at 0 dB and nothing sets a calibration yet.
constexpr std::array<core::Level<core::ddB>, 3> kInputCalibration{
    core::Level<core::ddB>{0}, core::Level<core::ddB>{0},
    core::Level<core::ddB>{0}};

/// Longest wait of a volume set, which the services and the HTTP layer ask.
constexpr std::chrono::milliseconds kVolumeTimeout{800};

/// A change of source on program v6 asks the volume when due, the route, the
/// profile and, for an output left muted, the unmute, one after the other:
/// nothing is muted before the route (svc::Crossfade). Even when each takes
/// all it may, with this margin for the work between them, it ends within
/// the reply time of the ports.
constexpr std::chrono::milliseconds kSourceChangeMargin{20};
static_assert(kRouteCommandTimeout + kSwitchCommandTimeout
                      + kProfileReplyBound + kVolumeTimeout
                      + kSourceChangeMargin
                  <= std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "a change of source must end within the time of its ports");

/// Steps in one unit of a Q of the audio profile, as the JSON writes it:
/// api::kFineDecimals decimals. What the app is shown is rounded so, and
/// comes back equal.
constexpr double kQStepsPerUnit = 1000;

/// The subsonic filter fixed in program v6, Butterworth of fourth order, as
/// the locked first band of the app.
constexpr std::uint32_t kSubsonicShownHz = 25;
constexpr double kSubsonicShownQ = 0.707;

/// Volume the app is shown for a silent chip: the bottom of the range it
/// sends, so that its slider reads zero.
constexpr double kShownSilenceDb = api::kGainDbRange.min;

/// How far a gain or a Q may be from the sound of the program and still be
/// the same sound, and the error of the subtraction that compares them.
constexpr double kSameSoundTolerance = 0.01;
constexpr double kSubtractionSlack = 1e-9;

/// Oldest sweep of the meters the app is shown: three sweep periods.
constexpr std::chrono::milliseconds kMeterMaxAge{3000};

/// Name of the health member of the SigmaStudio+ bridge.
constexpr std::string_view kBridgeSectionName = "sigma_bridge";

/// Health texts of dsp::BridgeState, in its order.
constexpr std::array<std::string_view, 3> kBridgeStateTokens{
    "closed", "listening", "connected"};

/// Health texts of dsp::ProgramOrigin, in its order.
constexpr std::array<std::string_view, 2> kProgramOriginTokens{
    "firmware", "foreign"};

/// Health texts of dsp::BridgeCloseReason, in its order.
constexpr std::array<std::string_view, 6> kBridgeCloseTokens{"none",
    "command", "idle", "analog_off", "update_started", "listen_failed"};

}  // namespace dsp_ports
