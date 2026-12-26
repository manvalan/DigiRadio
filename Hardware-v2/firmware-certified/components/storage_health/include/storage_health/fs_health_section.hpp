// uses-cert: stamp-file GOLD 06F7-6466-88CD-045C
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

/// The instants the "fs" member is written with.
// uses-cert: stamp GOLD E689-E3B5-758D-37AF
struct FsReadTimes {
    /// When the health is read.
    core::Instant<core::ms> now;
    /// When U3 last answered its ID; nothing before the first time.
    std::optional<core::Instant<core::ms>> idReadAt{};
};

/// The snapshot as a JSON object, with the time of a running format and the
/// age of the last ID counted up to now.
[[nodiscard]] std::string renderFsMember(const storage::FsSnapshot& snapshot,
                                         const FsReadTimes& times);

/// Health section over the published state; it touches no volume.
// uses-cert: stamp GOLD 406E-7216-038A-9E05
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
