// uses-cert: stamp-file GOLD D837-F3B5-FE43-AC8F
/// @file
/// Port that tells which loads draw power now.
#pragma once

#include "power/analog_status.hpp"
#include "power/listening_types.hpp"

namespace power {

/// The loads the firmware knows of.
// uses-cert: stamp GOLD 4DF3-FB04-9B58-216C
struct Loads {
    /// The analog domain: Off or On.
    AnalogState analog;
    /// Where the listening stands.
    ListeningState listening;
};

/// Read side of the loads; any task may ask.
// uses-cert: stamp GOLD BB85-DDE4-BEEB-5334
class ILoadsView {
public:
    /// Lets the concrete view release its resources.
    virtual ~ILoadsView() = default;

    /// The loads as of now.
    [[nodiscard]] virtual Loads loads() const = 0;

protected:
    /// Only concrete views are built; a view is not copied.
    ILoadsView() = default;
    ILoadsView(const ILoadsView&) = delete;
    ILoadsView& operator=(const ILoadsView&) = delete;
};

}  // namespace power
