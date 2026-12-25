// uses-cert: stamp-file GOLD 6929-C752-3893-A14A
/// @file
/// Strongest heard network, else the next one in turn.

#include "boot/network_chooser.hpp"

#include <algorithm>

namespace boot {

namespace {

/// Weaker signal, or the safe copy where the signal is equal.
// uses-cert: stamp GOLD 088D-2CC6-E0E5-5F13
bool isWeaker(const HeardNetwork& left, const HeardNetwork& right) noexcept
{
    if (left.rssi != right.rssi) {
        return left.rssi < right.rssi;
    }
    return left.origin > right.origin;
}

}  // namespace

// uses-cert: stamp GOLD 4BDD-1D6C-692F-64DA
std::optional<CredentialOrigin> NetworkChooser::choose(
    std::span<const SavedNetwork> saved,
    std::span<const HeardNetwork> heard) const noexcept
{
    if (saved.empty()) {
        return std::nullopt;
    }
    if (heard.empty()) {
        return saved[turn_ % saved.size()].origin;
    }
    return std::ranges::max(heard, isWeaker).origin;
}

// uses-cert: stamp GOLD B663-1FA7-07DB-AC91
void NetworkChooser::passTurn() noexcept
{
    ++turn_;
}

}  // namespace boot
