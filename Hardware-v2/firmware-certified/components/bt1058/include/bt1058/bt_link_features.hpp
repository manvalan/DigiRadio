// uses-cert: stamp-file GOLD 8AD6-10B4-FBD9-F9D1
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
#include "core/point.hpp"

namespace bt1058 {

/// The pairing window with the refusals of its commands, and the A2DP state.
// uses-cert: stamp GOLD 6F9D-D366-5126-D075
class BtLinkFeatures {
public:
    /// Takes in one event of the module, for the A2DP state.
    void onEvent(const BtEvent& event) noexcept;

    /// Takes the end of a command owned by Pairing or Audio; others are
    /// ignored.
    void onAnswer(const BtCommandAnswer& answer) noexcept;

    /// Closes the pairing window when its time has passed, and keeps the
    /// audio clock of the DSP for the lines that follow.
    void tick(core::Instant<core::ms> now, DspClock dsp) noexcept;

    /// Makes the module visible for pairing, or renews the window.
    void openPairing(core::Instant<core::ms> now) noexcept;

    /// The module has no power or is in reset: drops the window.
    void dropPairing() noexcept;

    /// Closes the window once, so that the module starts not visible.
    void closePairingAtStart() noexcept;

    /// Records that the pending pairing line was written.
    void markPairingSent() noexcept;

    /// The module was switched off or restarted: forgets the A2DP state.
    void forgetModule() noexcept;

    /// The module restarts: forgets the format of the stream.
    void forgetFormat() noexcept;

    /// The pairing window, to be read.
    [[nodiscard]] const BtPairingWindow& pairing() const noexcept;

    /// The A2DP state and the stream the module told, to be read.
    [[nodiscard]] const A2dpTracker& tracker() const noexcept;

    /// How many pairing commands the module refused.
    [[nodiscard]] std::uint32_t pairingRefusals() const noexcept;

private:
    BtPairingWindow pairing_;
    A2dpTracker tracker_;
    std::uint32_t pairingRefusals_ = 0;
};

}  // namespace bt1058
