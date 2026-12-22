// uses-cert: stamp-file GOLD 6D5E-613C-E5E4-D766
/// @file
/// Pairing window of the BT1058.

#include "bt1058/bt_pairing_window.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_pairing_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 4623-5C0A-3BE3-1602
void BtPairingWindow::open(std::uint32_t nowMs) noexcept
{
    openedMs_ = nowMs;
    if (state_ == BtPairingState::Closed ||
        state_ == BtPairingState::Closing) {
        enter(BtPairingState::Opening);
    }
}

// uses-cert: stamp GOLD FF0D-03B4-EDF0-DA67
void BtPairingWindow::close() noexcept
{
    if (state_ == BtPairingState::Opening || state_ == BtPairingState::Open) {
        enter(BtPairingState::Closing);
    }
}

// uses-cert: stamp GOLD C65A-88D6-9900-43CC
void BtPairingWindow::closeAtStart() noexcept
{
    if (start_ == Start::Owed && state_ == BtPairingState::Closed) {
        enter(BtPairingState::Closing);
    }
    start_ = Start::Done;
}

// uses-cert: stamp GOLD 69C7-DBF0-DCD3-5E21
void BtPairingWindow::tick(std::uint32_t nowMs) noexcept
{
    // The unsigned difference stays right across the wrap of the time.
    if (nowMs - openedMs_ >= kBtPairWindowMs) {
        close();
    }
}

// uses-cert: stamp GOLD 37A3-9853-E1B6-3894
void BtPairingWindow::forget() noexcept
{
    state_ = BtPairingState::Closed;
    line_ = Line::Due;
    start_ = Start::Owed;
    failures_ = 0;
}

// uses-cert: stamp GOLD 4858-F344-A31D-4201
void BtPairingWindow::markSent() noexcept { line_ = Line::Sent; }

// uses-cert: stamp GOLD 4E7F-B7E0-1748-650D
void BtPairingWindow::onAnswer(BtAnswerOutcome outcome) noexcept
{
    const Line answered = line_;
    line_ = Line::Due;
    if (answered == Line::Sent) {
        takeAnswer(outcome);
    }
}

// uses-cert: stamp GOLD 548D-468F-436C-3C24
BtPairingState BtPairingWindow::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 94C6-7A20-5B61-68AF
PairingHealth BtPairingWindow::health() const noexcept
{
    const bool stuck = state_ == BtPairingState::Closing &&
                       failures_ >= kBtPairAttempts;
    return stuck ? PairingHealth::Stuck : PairingHealth::Ok;
}

// uses-cert: stamp GOLD 0A82-CBCF-2FB8-D6AA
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

// uses-cert: stamp GOLD C595-7874-FEA3-56E4
void BtPairingWindow::enter(BtPairingState state) noexcept
{
    state_ = state;
    failures_ = 0;
    // A line still in flight was written for the state being left.
    if (line_ == Line::Sent) {
        line_ = Line::Stale;
    }
}

// uses-cert: stamp GOLD 7A5F-4728-4AA2-168F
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
