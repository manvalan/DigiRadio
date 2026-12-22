// uses-cert: stamp-file GOLD C5C0-8DC9-4E9C-698A
/// @file
/// Measures of the meters, carried out by the task that owns the bus.
#pragma once

#include <optional>

#include "dsp/boot_instant.hpp"
#include "dsp/level_meter.hpp"
#include "dsp/meter_probe.hpp"
#include "dsp/u14_ports.hpp"

namespace dsp {

/// Takes the measure left in the slot and answers it once due.
// uses-cert: stamp GOLD 0BE5-5A95-0666-EAAC
class MeterProbeJob final : public IDspJob {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 289F-8F6C-6E7B-6101
    MeterProbeJob(ProbeSlot& slot, LevelMeter& meter) noexcept
        : slot_(slot), meter_(meter) {}

    /// Takes a waiting request; reads both channels in the step where its
    /// time has come.
    void step(BootInstant now) override;

private:
    /// A request taken and not yet due.
    // uses-cert: stamp GOLD B3CE-2429-BC79-E13F
    struct Held {
        /// What was asked.
        ProbeSlot::Pending pending;
        /// When to read.
        BootInstant due;
    };

    void accept(BootInstant now);
    [[nodiscard]] ProbeAnswer measure(const ProbeRequest& asked);

    ProbeSlot& slot_;
    LevelMeter& meter_;
    std::optional<Held> held_;
};

}  // namespace dsp
