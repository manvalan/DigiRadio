// uses-cert: stamp-file GOLD F156-F057-73AF-57DD
/// @file
/// The state of the access point, shared between tasks.
#pragma once

#include <atomic>

#include "setup_ap/ap_state.hpp"

namespace setup_ap {

/// Written by the Wi-Fi task, read by the page and health tasks. State and
/// fault are read one at a time: for one sample they may come from two
/// publications, which only a health card shows.
// uses-cert: stamp GOLD B0DE-1FDF-B821-885F
class ApStateCell {
public:
    /// Starts closed, with no fault.
    ApStateCell() noexcept = default;

    /// Publishes the state and why it is so.
    void publish(ApState state, ApFault fault) noexcept;

    /// The state last published.
    [[nodiscard]] ApState state() const noexcept;

    /// The fault last published.
    [[nodiscard]] ApFault fault() const noexcept;

private:
    std::atomic<ApState> state_{ApState::Off};
    std::atomic<ApFault> fault_{ApFault::None};
};

}  // namespace setup_ap
