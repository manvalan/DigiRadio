// uses-cert: stamp-file GOLD 52F5-1FCF-B4A9-8DB5
/// @file
/// Measures of the meters, carried out by the task that owns the bus.

#include "dsp/meter_probe_job.hpp"

namespace dsp {

// uses-cert: stamp GOLD 77BA-B932-0760-D1DC
void MeterProbeJob::step(BootInstant now)
{
    accept(now);
    if (!held_ || now < held_->due) {
        return;
    }
    slot_.answer(held_->pending.ticket, measure(held_->pending.request));
    held_.reset();
}

/// Takes a new request when none is held.
// uses-cert: stamp GOLD 3705-1853-DE8A-2CCA
void MeterProbeJob::accept(BootInstant now)
{
    if (held_) {
        return;
    }
    if (const auto next = slot_.take()) {
        held_.emplace(
            *next, now.after(core::toChrono(next->request.after)));
    }
}

/// The two channels, one after the other.
// uses-cert: stamp GOLD 8693-9035-9B49-6E38
ProbeAnswer MeterProbeJob::measure(const ProbeRequest& asked)
{
    const auto left = meter_.read(asked.meter.left, asked.spread);
    if (!left) {
        return std::unexpected(left.error());
    }
    return meter_.read(asked.meter.right, asked.spread)
        .transform([&left](core::Level<core::ddBFS> right) {
            return StereoLevel{*left, right};
        });
}

}  // namespace dsp
