// uses-cert: stamp-file GOLD 82B3-0471-2362-D24E
/// @file
/// The "fs" member of the health card.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "core/monotonic_clock.hpp"
#include "storage/fs_service.hpp"

namespace storage_health {

/// The snapshot as a JSON object, with the time of a running format
/// counted up to now.
[[nodiscard]] std::string renderFsMember(const storage::FsSnapshot& snapshot,
                                         core::Instant<core::ms> now);

/// Health section over the published state; it touches no volume.
// uses-cert: stamp GOLD C730-2293-824B-1170
class FsHealthSection final : public boot::IHealthSection {
public:
    /// Reads the service and the clock, which must outlive the section.
    // uses-cert: stamp GOLD F55F-652F-A0D7-8B27
    FsHealthSection(const storage::FsService& source,
                    const core::IMonotonicClock& clock) noexcept
        : source_{source}, clock_{clock}
    {
    }

    [[nodiscard]] boot::SectionName name() const override;

    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const storage::FsService& source_;
    const core::IMonotonicClock& clock_;
};

}  // namespace storage_health
