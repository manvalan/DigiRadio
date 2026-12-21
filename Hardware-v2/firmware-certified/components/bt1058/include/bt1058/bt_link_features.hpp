// uses-cert: stamp-file GOLD 73CF-9BC0-062C-E15E
/// @file
/// What the module offers on top of the link: the pairing window and the
/// A2DP state. No input or output.
#pragma once

#include <cstdint>
#include <optional>

#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_pairing_window.hpp"

namespace bt1058 {

/// The pairing window with the refusals of its commands, and the A2DP state.
// uses-cert: stamp GOLD 2C30-859A-6ECD-CFD8
class BtLinkFeatures {
public:
    /// Takes in one event of the module, for the A2DP state.
    void onEvent(const BtEvent& event) noexcept;

    /// Takes the end of a command owned by Pairing or Audio; others are
    /// ignored.
    void onAnswer(const BtCommandAnswer& answer) noexcept;

    /// Closes the pairing window when its time has passed.
    void tick(std::uint32_t nowMs) noexcept;

    /// Makes the module visible for pairing, or renews the window.
    void openPairing(std::uint32_t nowMs) noexcept;

    /// Ends the visibility for pairing.
    void closePairing() noexcept;

    /// The module has no power or is in reset: drops the window.
    void dropPairing() noexcept;

    /// Records that the pending pairing line was written.
    void markPairingSent() noexcept;

    /// The module was switched off or restarted: forgets the A2DP state.
    void forgetModule() noexcept;

    /// PairOn or PairOff still to be sent; empty when there is nothing.
    [[nodiscard]] std::optional<BtAtCommand> pendingPairing() const noexcept;

    /// Whether the module is to be visible for pairing.
    [[nodiscard]] bool isPairingOpen() const noexcept;

    /// The last A2DP state the module told.
    [[nodiscard]] A2dpState a2dp() const noexcept;

    /// How many pairing commands the module refused.
    [[nodiscard]] std::uint32_t pairingRefusals() const noexcept;

private:
    BtPairingWindow pairing_;
    A2dpTracker tracker_;
    std::uint32_t pairingRefusals_ = 0;
};

}  // namespace bt1058
