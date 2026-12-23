// uses-cert: stamp-file GOLD E36A-5EC6-98FE-ED6A
/// @file
/// The "fs" member of the health card.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "storage/fs_service.hpp"
#include "storage_health/fs_task_gauges.hpp"

namespace storage_health {

/// The snapshot and the figures of the tasks as a JSON object. A measure
/// that was not taken is null.
[[nodiscard]] std::string renderFsMember(const storage::FsSnapshot& snapshot,
                                         const FsTaskFigures& figures);

/// Health section over the published state; it touches no volume. It has
/// no figures of the tasks, which it shows as not measured.
// uses-cert: stamp GOLD 55D4-A7F2-610F-35C0
class FsHealthSection final : public boot::IHealthSection {
public:
    /// Reads the service, which must outlive the section.
    // uses-cert: stamp GOLD 9209-7F0B-0A08-797D
    explicit FsHealthSection(const storage::FsService& source) noexcept
        : source_{source}
    {
    }

    [[nodiscard]] boot::SectionName name() const override;

    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const storage::FsService& source_;
};

}  // namespace storage_health
