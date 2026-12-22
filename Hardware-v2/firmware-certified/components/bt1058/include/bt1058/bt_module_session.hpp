// uses-cert: stamp-file GOLD 05BC-4996-EFDF-2868
/// @file
/// The conversation with a powered BT1058, with no input or output.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_link_features.hpp"
#include "bt1058/bt_link_watch.hpp"
#include "bt1058/bt_power_sequencer.hpp"
#include "bt1058/bt_settings_supervisor.hpp"
#include "core/point.hpp"
#include "boot/bt_status.hpp"

namespace bt1058 {

/// A line to be written on the UART, and who its answer belongs to.
// uses-cert: stamp GOLD 7D54-1C9B-EB10-F475
struct BtOutgoing {
    /// The line, with its line end.
    std::string_view line;
    /// Who writes it.
    BtCommandOwner owner;
};

/// Decides what to say to the module and takes in what it says, on the
/// instant it is given. The caller reads the lines,
/// writes the ones of nextLine() and tells the phase of the power sequence.
/// One command is in flight at a time: any in phase Ready, only the ping in
/// phase WaitingModule. When the settings are done the pairing window is
/// closed once. Off, ResetLow and NoAnswer drop the pairing window.
// uses-cert: stamp GOLD 9679-A756-B825-E664
class BtModuleSession {
public:
    /// Takes in one line of the module.
    void onEvent(const BtEvent& event, core::Instant<core::ms> now);

    /// Moves on to the time and to the phase of the power sequence.
    void tick(core::Instant<core::ms> now, BtPhase phase);

    /// The line to write now, when there is one: settings first, then the
    /// pairing window, then the query of the A2DP state every
    /// kBtA2dpPollPeriodMs while Ready with the settings done, then the
    /// ping.
    [[nodiscard]] std::optional<BtOutgoing> nextLine(
        core::Instant<core::ms> now) const;

    /// Records that the line of nextLine() was written.
    void markWritten(BtCommandOwner owner, core::Instant<core::ms> now);

    /// What the power sequencer is to be told: Lost also when the pairing
    /// window cannot be closed.
    [[nodiscard]] ModuleSignal moduleSignal() const noexcept;

    /// The signal was passed on: forgets that the module was heard.
    void consumeSignal() noexcept;

    /// Makes the module visible for pairing, or renews the window.
    void openPairing(core::Instant<core::ms> now) noexcept;

    /// Ends the visibility for pairing.
    void closePairing() noexcept;

    /// The pairing window and the A2DP state, to be read.
    [[nodiscard]] const BtLinkFeatures& features() const noexcept;

    /// Where the module is, for the health card.
    [[nodiscard]] boot::BtStatus status(BtPhase phase) const noexcept;

private:
    void routeAnswer(core::Instant<core::ms> now);
    void enterPhase(core::Instant<core::ms> now, BtPhase phase);

    BtCommandChannel channel_;
    BtSettingsSupervisor settings_;
    BtLinkFeatures features_;
    BtLinkWatch link_;
    BtPhase phase_ = BtPhase::Off;
};

}  // namespace bt1058
