// uses-cert: stamp-file GOLD D931-C529-F616-1B30
/// @file
/// State of the copy, written by the Wi-Fi task and read by the health card.
#pragma once

#include <atomic>

#include "boot/mirror_outcome.hpp"

namespace boot {

/// Publishes the state of the copy to other tasks. It names no network.
// uses-cert: stamp GOLD 80E3-C3FA-4AD3-1C47
class MirrorStatusCell {
public:
    /// Publishes the state.
    void set(MirrorOutcome outcome) noexcept;

    /// The last published state, NotSettled before any.
    [[nodiscard]] MirrorOutcome get() const noexcept;

private:
    std::atomic<MirrorOutcome> outcome_{MirrorOutcome::NotSettled};
};

}  // namespace boot
