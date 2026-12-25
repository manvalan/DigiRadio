// uses-cert: stamp-file GOLD 4A42-6DC1-2F24-B086
/// @file
/// Which saved network to join next.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "boot/join_failure.hpp"
#include "boot/saved_network.hpp"

namespace boot {

/// Chooses the strongest saved network that was heard; with equal signal the
/// production one. The network that last refused its password comes after
/// every other heard one. With none heard, the saved networks take turns.
// uses-cert: stamp GOLD 2ADF-A161-FF1C-D386
class NetworkChooser {
public:
    /// The network to join; empty only when none is saved.
    [[nodiscard]] std::optional<CredentialOrigin> choose(
        std::span<const SavedNetwork> saved,
        std::span<const HeardNetwork> heard) const noexcept;

    /// Remembers a refused password; other failures change nothing.
    void noteFailure(const JoinFailure& failure);

    /// A look that heard none is over: the next saved network is up.
    void passTurn() noexcept;

private:
    std::size_t turn_ = 0;
    std::optional<WifiCredentials> refused_;
};

}  // namespace boot
