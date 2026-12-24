// uses-cert: stamp-file GOLD 7412-8DDD-AED5-3BBF
/// @file
/// State of the copy, written by the Wi-Fi task and read by the health card.
#pragma once

#include <atomic>

#include "boot/mirror_outcome.hpp"

namespace boot {

/// Publishes the state of the copy to other tasks. It names no network.
// uses-cert: stamp GOLD BA99-110C-F74C-9A8C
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
