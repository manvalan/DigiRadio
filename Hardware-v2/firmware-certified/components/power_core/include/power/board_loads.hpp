// uses-cert: stamp-file GOLD 9247-56C7-DD65-98DA
/// @file
/// The loads as the views of the board tell them.
#pragma once

#include "boot/analog_view.hpp"
#include "core/monotonic_clock.hpp"
#include "power/loads_view.hpp"

namespace power {

/// What the loads are read from; everything outlives the reader.
// uses-cert: stamp GOLD 4075-3928-1E9E-D9BC
struct LoadViews {
    /// The analog domain.
    const boot::IAnalogView& analog;
    /// The listening.
    const IListeningView& listening;
    /// The time the listening is asked at.
    const core::IMonotonicClock& clock;
};

/// Reads the loads from the views; it keeps nothing.
// uses-cert: stamp GOLD D645-7073-C33D-2ED2
class BoardLoads final : public ILoadsView {
public:
    /// Reads from these views.
    // uses-cert: stamp GOLD A1FA-C738-0A93-5A6D
    explicit BoardLoads(const LoadViews& views) noexcept : views_(views) {}

    /// The loads as of now.
    [[nodiscard]] Loads loads() const override;

private:
    LoadViews views_;
};

}  // namespace power
