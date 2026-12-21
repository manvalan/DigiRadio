// uses-cert: stamp-file GOLD D4AB-B19E-B6D5-AF16
/// @file
/// Pairing window of the BT1058.

#include "bt1058/bt_pairing_window.hpp"

#include <cstdint>
#include <optional>

#include "bt1058/bt_pairing_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 0142-9F9B-DED6-212A
void BtPairingWindow::open(std::uint32_t nowMs) noexcept
{
    openedMs_ = nowMs;
    pending_ = BtAtCommand::PairOn;
}

// uses-cert: stamp GOLD F784-6846-2A7C-605E
void BtPairingWindow::close() noexcept
{
    if (!isOpen()) {
        return;
    }
    openedMs_.reset();
    pending_ = BtAtCommand::PairOff;
}

// uses-cert: stamp GOLD 0074-C9D0-99E9-4DA7
void BtPairingWindow::tick(std::uint32_t nowMs) noexcept
{
    if (isOpen() && nowMs - *openedMs_ >= kBtPairWindowMs) {
        close();
    }
}

// uses-cert: stamp GOLD 3F17-1CD7-E7E8-8A3D
void BtPairingWindow::markSent() noexcept { pending_.reset(); }

// uses-cert: stamp GOLD AE2E-D10D-01BB-7AA6
bool BtPairingWindow::isOpen() const noexcept
{
    return openedMs_.has_value();
}

// uses-cert: stamp GOLD AD56-CC59-543C-B8D8
std::optional<BtAtCommand> BtPairingWindow::pending() const noexcept
{
    return pending_;
}

}  // namespace bt1058
