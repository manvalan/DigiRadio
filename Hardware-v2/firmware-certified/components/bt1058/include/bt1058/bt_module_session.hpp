// uses-cert: stamp-file GOLD A4BA-D6C6-5AE9-B81A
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

/// Decides what to say to the module and takes in what it says, on the time
/// it is given (32-bit milliseconds, with wrap). The caller reads the lines,
/// writes the ones of nextLine() and tells the phase of the power sequence.
/// One command is in flight at a time: any in phase Ready, only the ping in
/// phase WaitingModule. When the settings are done the pairing window is
/// closed once. Off, ResetLow and NoAnswer drop the pairing window.
// uses-cert: stamp GOLD 5D37-95D8-BD02-B26E
class BtModuleSession {
public:
    /// Takes in one line of the module.
    void onEvent(const BtEvent& event, std::uint32_t nowMs);

    /// Moves on to the time and to the phase of the power sequence.
    void tick(std::uint32_t nowMs, BtPhase phase);

    /// The line to write now, when there is one: settings first, then the
    /// pairing window, then the query of the A2DP state every
    /// kBtA2dpPollPeriodMs while Ready with the settings done, then the
    /// ping.
    [[nodiscard]] std::optional<BtOutgoing> nextLine(
        std::uint32_t nowMs) const;

    /// Records that the line of nextLine() was written.
    void markWritten(BtCommandOwner owner, std::uint32_t nowMs);

    /// What the power sequencer is to be told: Lost also when the pairing
    /// window cannot be closed.
    [[nodiscard]] ModuleSignal moduleSignal() const noexcept;

    /// The signal was passed on: forgets that the module was heard.
    void consumeSignal() noexcept;

    /// Makes the module visible for pairing, or renews the window.
    void openPairing(std::uint32_t nowMs) noexcept;

    /// Ends the visibility for pairing.
    void closePairing() noexcept;

    /// The pairing window and the A2DP state, to be read.
    [[nodiscard]] const BtLinkFeatures& features() const noexcept;

    /// Where the module is, for the health card.
    [[nodiscard]] boot::BtStatus status(BtPhase phase) const noexcept;

private:
    void routeAnswer(std::uint32_t nowMs);
    void enterPhase(std::uint32_t nowMs, BtPhase phase);

    BtCommandChannel channel_;
    BtSettingsSupervisor settings_;
    BtLinkFeatures features_;
    BtLinkWatch link_;
    BtPhase phase_ = BtPhase::Off;
};

}  // namespace bt1058
