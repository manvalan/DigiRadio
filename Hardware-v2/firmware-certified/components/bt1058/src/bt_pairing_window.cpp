// uses-cert: stamp-file GOLD A28B-137C-CD56-AE23
/// @file
/// Pairing window of the BT1058.

#include "bt1058/bt_pairing_window.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_pairing_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 2A81-327B-5C2A-6E81
void BtPairingWindow::open(core::Instant<core::ms> now) noexcept
{
    opened_ = now;
    if (state_ == BtPairingState::Closed ||
        state_ == BtPairingState::Closing) {
        enter(BtPairingState::Opening);
    }
}

// uses-cert: stamp GOLD FF28-2E1C-FF9E-D9C3
void BtPairingWindow::close() noexcept
{
    if (state_ == BtPairingState::Opening || state_ == BtPairingState::Open) {
        enter(BtPairingState::Closing);
    }
}

// uses-cert: stamp GOLD 71E8-3CBB-5353-9CF5
void BtPairingWindow::closeAtStart() noexcept
{
    if (start_ == Start::Owed && state_ == BtPairingState::Closed) {
        enter(BtPairingState::Closing);
    }
    start_ = Start::Done;
}

// uses-cert: stamp GOLD 1033-8FF4-53CF-AAB5
void BtPairingWindow::tick(core::Instant<core::ms> now) noexcept
{
    if (now - opened_ >= core::Delay<core::ms>{kBtPairWindowMs}) {
        close();
    }
}

// uses-cert: stamp GOLD 8242-B126-901A-56C7
void BtPairingWindow::forget() noexcept
{
    state_ = BtPairingState::Closed;
    line_ = Line::Due;
    start_ = Start::Owed;
    failures_ = 0;
}

// uses-cert: stamp GOLD FA03-60FF-028F-CC89
void BtPairingWindow::markSent() noexcept { line_ = Line::Sent; }

// uses-cert: stamp GOLD 452D-1719-A400-6DE2
void BtPairingWindow::onAnswer(BtAnswerOutcome outcome) noexcept
{
    const Line answered = line_;
    line_ = Line::Due;
    if (answered == Line::Sent) {
        takeAnswer(outcome);
    }
}

// uses-cert: stamp GOLD 5ABB-570E-DE54-7F01
BtPairingState BtPairingWindow::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 0685-05BA-96E2-E46C
PairingHealth BtPairingWindow::health() const noexcept
{
    const bool stuck = state_ == BtPairingState::Closing &&
                       failures_ >= kBtPairAttempts;
    return stuck ? PairingHealth::Stuck : PairingHealth::Ok;
}

// uses-cert: stamp GOLD 4037-11D7-BC34-DB58
std::optional<BtAtCommand> BtPairingWindow::pending() const noexcept
{
    if (line_ != Line::Due || health() == PairingHealth::Stuck) {
        return std::nullopt;
    }
    if (state_ == BtPairingState::Opening) {
        return BtAtCommand::PairOn;
    }
    if (state_ == BtPairingState::Closing) {
        return BtAtCommand::PairOff;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD A4F2-4388-6EE2-9945
void BtPairingWindow::enter(BtPairingState state) noexcept
{
    state_ = state;
    failures_ = 0;
    // A line still in flight was written for the state being left.
    if (line_ == Line::Sent) {
        line_ = Line::Stale;
    }
}

// uses-cert: stamp GOLD E3DC-4461-5033-3FC3
void BtPairingWindow::takeAnswer(BtAnswerOutcome outcome) noexcept
{
    const bool opening = state_ == BtPairingState::Opening;
    if (outcome == BtAnswerOutcome::Ok) {
        state_ = opening ? BtPairingState::Open : BtPairingState::Closed;
        failures_ = 0;
    } else if (opening && outcome == BtAnswerOutcome::Error) {
        state_ = BtPairingState::Closed;
    } else if (++failures_ >= kBtPairAttempts && opening) {
        // PairOn may have reached the module all the same.
        enter(BtPairingState::Closing);
    }
}

}  // namespace bt1058
