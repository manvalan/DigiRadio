// uses-cert: stamp-file GOLD 2803-C741-4FD0-1849
/// @file
/// The health of the radio with the outcome of the first copy to U3.
#pragma once

#include "radio/image_mirror_report.hpp"
#include "radio/radio_health.hpp"
#include "radio/radio_health_source.hpp"
#include "radio_health/radio_health_bridge.hpp"

namespace radio_health {

/// The health of a radio bound later, whose images carry what the first
/// copy to U3 did: the copy runs on the fs task, not on the radio one.
/// Bind once; any task may read.
// uses-cert: stamp GOLD 2DB0-D2DB-3830-31A0
class MirroredHealth final : public radio::IRadioHealthSource {
public:
    /// Reads the copy it is given, which must outlive this source.
    explicit MirroredHealth(const radio::IMirrorReport& mirror) noexcept;

    /// Reads this radio from now on; it must outlive this source.
    void bind(const radio::IRadioHealthSource& radio) noexcept;

    /// The health of the bound radio, with the outcome of the copy in its
    /// images; an empty health before the bind.
    [[nodiscard]] radio::RadioHealth health() const override;

private:
    RadioHealthBridge radio_;
    const radio::IMirrorReport& mirror_;
};

}  // namespace radio_health
