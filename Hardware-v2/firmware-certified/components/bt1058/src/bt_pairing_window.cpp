// uses-cert: stamp-file GOLD 51F0-C900-9F4B-143F
/// @file
/// Pairing window of the BT1058.

#include "bt1058/bt_pairing_window.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_pairing_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 08B2-CC06-3802-C0DE
void BtPairingWindow::open(std::uint32_t nowMs) noexcept
{
    openedMs_ = nowMs;
    pending_ = BtAtCommand::PairOn;
}

// uses-cert: stamp GOLD 2600-522B-CAF2-72D8
void BtPairingWindow::close() noexcept
{
    if (!isOpen()) {
        return;
    }
    openedMs_.reset();
    pending_ = BtAtCommand::PairOff;
}

// uses-cert: stamp GOLD 5056-4103-B094-4CFE
void BtPairingWindow::tick(std::uint32_t nowMs) noexcept
{
    if (isOpen() && nowMs - *openedMs_ >= kBtPairWindowMs) {
        close();
    }
}

// uses-cert: stamp GOLD 2454-FCB7-673E-8AEA
void BtPairingWindow::forget() noexcept
{
    openedMs_.reset();
    pending_.reset();
}

// uses-cert: stamp GOLD AC9E-CFEE-EF9D-C3D4
void BtPairingWindow::markSent() noexcept { pending_.reset(); }

// uses-cert: stamp GOLD 267E-AEA7-E946-12C1
bool BtPairingWindow::isOpen() const noexcept
{
    return openedMs_.has_value();
}

// uses-cert: stamp GOLD 0075-C3E0-C849-D2DE
std::optional<BtAtCommand> BtPairingWindow::pending() const noexcept
{
    return pending_;
}

}  // namespace bt1058
