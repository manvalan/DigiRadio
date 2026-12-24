// uses-cert: stamp-file GOLD 54D5-6F94-EB5E-0DBF
/// @file
/// The member of the health card about the Bluetooth module.
#pragma once

#include <optional>

#include "boot/bt_status.hpp"
#include "boot/health_section.hpp"
#include "boot/speaker_listening.hpp"

namespace boot {

/// Writes "bt" as an object with the state last published in the cell.
// uses-cert: stamp GOLD 9C54-DE98-BB38-804E
class BtHealthSection final : public IHealthSection {
public:
    /// Reads both, which must outlive the section.
    BtHealthSection(const BtStatusCell& status,
                    const ISpeakerReading& speaker) noexcept;

    /// The name of the member, "bt".
    [[nodiscard]] SectionName name() const override;

    /// The object with the member "status", the name of the state, and "fw",
    /// the version of the module, once it told it, and "profile_before", the
    /// PROFILE to put back, once one was replaced. Then "i2s_rate_hz",
    /// "a2dp_rate_hz" and "codec", null while not known, and
    /// "streaming_before_dsp", and "discarded_lines", the lines of the
    /// format and the +PLAYSTAT dropped as not valid since the module was
    /// powered. Last
    /// "speaker", one of "unknown", "none", "linked", "listening" and
    /// "paused", and "speaker_since_ms", the uptime of its last change, null
    /// while unknown.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const BtStatusCell& status_;
    const ISpeakerReading& speaker_;
};

}  // namespace boot
