// uses-cert: stamp-file GOLD 296D-065D-7183-1393
/// @file
/// The conversation with a powered BT1058, with no input or output.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_dsp_clock_view.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_link_features.hpp"
#include "bt1058/bt_link_watch.hpp"
#include "bt1058/bt_power_sequencer.hpp"
#include "bt1058/bt_settings_supervisor.hpp"
#include "bt1058/bt_speaker_job.hpp"
#include "core/point.hpp"
#include "boot/bt_status.hpp"

namespace bt1058 {

/// What the module offers on top of the link: the pairing window with the
/// A2DP state, and the order being carried out.
// uses-cert: stamp GOLD EF40-0E2B-9192-55CB
struct BtSessionFeatures {
    /// Pairing window and A2DP state.
    BtLinkFeatures link;
    /// Searches, connections and the like.
    BtSpeakerJob job;
};

/// What the session stands in at one tick, outside the module itself.
// uses-cert: stamp GOLD CB10-E4D9-8F0E-45B1
struct BtConditions {
    /// Phase of the power sequence.
    BtPhase phase;
    /// Audio clock the DSP gives the module.
    DspClock dsp;
};

/// Decides what to say to the module and takes in what it says, on the
/// instant it is given. The caller reads the lines, writes the ones of
/// nextLine() and tells the phase of the power sequence. One command is in
/// flight at a time: any in phase Ready, only the ping in phase
/// WaitingModule. An order of job() runs only while the status is Ready, and
/// then it alone writes: no ping, query or pairing line. When the settings
/// are done the pairing window is closed once. Off, ResetLow and NoAnswer
/// drop the pairing window.
// uses-cert: stamp GOLD C0E8-C48D-E03C-9933
class BtModuleSession {
public:
    /// Takes in one line of the module.
    void onEvent(const BtEvent& event, core::Instant<core::ms> now);

    /// Moves on to the time, to the phase of the power sequence and to the
    /// audio clock of the DSP. Without that clock no line of the settings
    /// goes out, the ping goes on and the status is WaitingDsp.
    void tick(core::Instant<core::ms> now, BtConditions at);

    /// The line to write now, when there is one: settings first, then the
    /// pairing window, then the query of the A2DP state every
    /// kBtA2dpPollPeriodMs while Ready with the settings done, then the
    /// ping.
    [[nodiscard]] std::optional<BtOutgoing> nextLine(
        core::Instant<core::ms> now) const;

    /// Records that the line of nextLine() was written.
    void markWritten(const BtOutgoing& written, core::Instant<core::ms> now);

    /// What the power sequencer is to be told: Lost also when the pairing
    /// window cannot be closed.
    [[nodiscard]] ModuleSignal moduleSignal() const noexcept;

    /// The signal was passed on: forgets that the module was heard.
    void consumeSignal() noexcept;

    /// Makes the module visible for pairing, or renews the window.
    void openPairing(core::Instant<core::ms> now) noexcept;

    /// The order being carried out: searches, connections and the like.
    [[nodiscard]] BtSpeakerJob& job() noexcept;

    /// The pairing window and the A2DP state, to be read.
    [[nodiscard]] const BtLinkFeatures& features() const noexcept;

    /// Where the module is, for the health card.
    [[nodiscard]] boot::BtStatus status(BtPhase phase) const noexcept;

private:
    void routeAnswer(core::Instant<core::ms> now);
    void enterPhase(core::Instant<core::ms> now, BtPhase phase);

    BtCommandChannel channel_;
    BtSettingsSupervisor settings_;
    BtSessionFeatures extras_;
    BtLinkWatch link_;
    BtPhase phase_ = BtPhase::Off;
};

}  // namespace bt1058
