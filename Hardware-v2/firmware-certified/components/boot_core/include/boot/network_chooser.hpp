// uses-cert: stamp-file GOLD CB9E-0D4B-571D-9CD1
/// @file
/// Which saved network to join next.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "boot/saved_network.hpp"

namespace boot {

/// Chooses the strongest saved network that was heard; with equal signal the
/// production one. With none heard, the saved networks take turns.
// uses-cert: stamp GOLD E3EF-4085-FA0D-C559
class NetworkChooser {
public:
    /// The network to join; empty only when none is saved.
    [[nodiscard]] std::optional<CredentialOrigin> choose(
        std::span<const SavedNetwork> saved,
        std::span<const HeardNetwork> heard) const noexcept;

    /// A look that heard none is over: the next saved network is up.
    void passTurn() noexcept;

private:
    std::size_t turn_ = 0;
};

}  // namespace boot
