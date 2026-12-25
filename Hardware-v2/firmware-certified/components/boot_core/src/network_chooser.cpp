// uses-cert: stamp-file GOLD F7FA-A6C0-CE23-FD66
/// @file
/// Strongest heard network, else the next one in turn.

#include "boot/network_chooser.hpp"

#include <algorithm>

#include "boot/safe_copy_credentials.hpp"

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

/// True when the saved network of this origin is the refused one.
// uses-cert: stamp GOLD 6188-34AE-A00F-69EC
bool isRefused(std::span<const SavedNetwork> saved, CredentialOrigin origin,
               const std::optional<WifiCredentials>& refused) noexcept
{
    return refused && std::ranges::any_of(saved, [&](const SavedNetwork& one) {
        return one.origin == origin && sameNetwork(one.credentials, *refused);
    });
}

}  // namespace

// uses-cert: stamp GOLD DBA0-C073-CD80-C309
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
    const auto ranksBelow = [&](const HeardNetwork& left,
                                const HeardNetwork& right) {
        const bool refused = isRefused(saved, left.origin, refused_);
        return refused != isRefused(saved, right.origin, refused_)
                   ? refused
                   : isWeaker(left, right);
    };
    return std::ranges::max(heard, ranksBelow).origin;
}

// uses-cert: stamp GOLD DCD1-D321-93A7-0733
void NetworkChooser::passTurn() noexcept
{
    ++turn_;
}

// uses-cert: stamp GOLD CB29-44D2-2165-C660
void NetworkChooser::noteFailure(const JoinFailure& failure)
{
    if (failure.cause == JoinFailureCause::Authentication) {
        refused_ = failure.network;
    }
}

}  // namespace boot
