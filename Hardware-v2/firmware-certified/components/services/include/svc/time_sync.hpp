// uses-cert: stamp-file GOLD 50A6-6D1B-9F6E-B59A
/// @file
/// Carries the samples of the sources of the time to the clock.
#pragma once

#include <span>

#include "svc/time_ports.hpp"

namespace svc {

/// One round offers to the sink the latest sample of every source.
// uses-cert: stamp GOLD B0AD-0602-64EC-F4B3
class TimeSync {
public:
    /// The sources, in the order they are asked, and the sink: the array
    /// and every object must outlive the round.
    TimeSync(std::span<const ITimeSource* const> sources, ITimeSink& sink);

    /// Offers every latest sample; the sink decides which one counts.
    void step();

private:
    std::span<const ITimeSource* const> sources_;
    ITimeSink& sink_;
};

}  // namespace svc
