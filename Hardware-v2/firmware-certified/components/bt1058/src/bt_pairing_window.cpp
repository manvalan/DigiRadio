// uses-cert: stamp-file GOLD DDBF-D6CE-F7F5-3C38
/// @file
/// Pairing window of the BT1058.

#include "bt1058/bt_pairing_window.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_pairing_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD AF42-5C5E-83C0-4F98
void BtPairingWindow::open(core::Instant<core::ms> now) noexcept
{
    opened_ = now;
    if (state_ == BtPairingState::Closed ||
        state_ == BtPairingState::Closing) {
        enter(BtPairingState::Opening);
    }
}

// uses-cert: stamp GOLD 263E-0E69-635C-4DE9
void BtPairingWindow::close() noexcept
{
    if (state_ == BtPairingState::Opening || state_ == BtPairingState::Open) {
        enter(BtPairingState::Closing);
    }
}

// uses-cert: stamp GOLD A3F7-C681-28E4-C362
void BtPairingWindow::closeAtStart() noexcept
{
    if (start_ == Start::Owed && state_ == BtPairingState::Closed) {
        enter(BtPairingState::Closing);
    }
    start_ = Start::Done;
}

// uses-cert: stamp GOLD 19AC-48C4-6AD1-5285
void BtPairingWindow::tick(core::Instant<core::ms> now) noexcept
{
    if (now - opened_ >= core::Delay<core::ms>{kBtPairWindowMs}) {
        close();
    }
}

// uses-cert: stamp GOLD BAB8-DAF4-DE48-F071
void BtPairingWindow::forget() noexcept
{
    state_ = BtPairingState::Closed;
    line_ = Line::Due;
    start_ = Start::Owed;
    failures_ = 0;
}

// uses-cert: stamp GOLD 3F6C-1F8D-CD71-99CC
void BtPairingWindow::markSent() noexcept { line_ = Line::Sent; }

// uses-cert: stamp GOLD 8375-F52D-0BCF-AC3F
void BtPairingWindow::onAnswer(BtAnswerOutcome outcome) noexcept
{
    const Line answered = line_;
    line_ = Line::Due;
    if (answered == Line::Sent) {
        takeAnswer(outcome);
    }
}

// uses-cert: stamp GOLD DE92-F276-EF4E-05E9
BtPairingState BtPairingWindow::state() const noexcept { return state_; }

// uses-cert: stamp GOLD CC74-7A15-AE44-4675
PairingHealth BtPairingWindow::health() const noexcept
{
    const bool stuck = state_ == BtPairingState::Closing &&
                       failures_ >= kBtPairAttempts;
    return stuck ? PairingHealth::Stuck : PairingHealth::Ok;
}

// uses-cert: stamp GOLD 2FD5-8D2B-DFDE-1DD6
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

// uses-cert: stamp GOLD B7F3-740B-63EA-22C5
void BtPairingWindow::enter(BtPairingState state) noexcept
{
    state_ = state;
    failures_ = 0;
    // A line still in flight was written for the state being left.
    if (line_ == Line::Sent) {
        line_ = Line::Stale;
    }
}

// uses-cert: stamp GOLD C381-DA88-FDC0-7857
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
