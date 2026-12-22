// uses-cert: stamp-file GOLD 6A77-18EB-3233-98B0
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
// uses-cert: stamp GOLD 0358-5531-02A3-6DDA
class FsHealthSection final : public boot::IHealthSection {
public:
    /// Reads the service, which must outlive the section.
    // uses-cert: stamp GOLD 9209-7F0B-0A08-797D
    explicit FsHealthSection(const storage::FsService& source) noexcept
        : source_{source}
    {
    }

    [[nodiscard]] std::string_view name() const override;

    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const storage::FsService& source_;
};

}  // namespace storage_health
