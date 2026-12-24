// uses-cert: stamp-file GOLD 8F5E-338D-885E-7430
/// @file
/// The "fs" member of the health card.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "storage/fs_service.hpp"

namespace storage_health {

/// The snapshot as a JSON object.
[[nodiscard]] std::string renderFsMember(const storage::FsSnapshot& snapshot);

/// Health section over the published state; it touches no volume.
// uses-cert: stamp GOLD 6D42-E585-BF4D-5828
class FsHealthSection final : public boot::IHealthSection {
public:
    /// Reads the service, which must outlive the section.
    // uses-cert: stamp GOLD 67CD-71F0-6ABC-3811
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
