// uses-cert: stamp-file GOLD 54F1-02D9-7D8D-09AA
/// @file
/// The HTTP format port over the filesystem service.
#pragma once

#include "api/fs_control.hpp"
#include "storage/fs_service.hpp"

namespace storage_health {

/// api::IFsControl over FsService.
// uses-cert: stamp GOLD 9126-DBE0-6AD8-34A6
class FsControl final : public api::IFsControl {
public:
    /// Asks the service, which must outlive this object.
    // uses-cert: stamp GOLD 7B14-CDA8-7D74-6CB0
    explicit FsControl(storage::FsService& service) noexcept
        : service_{service}
    {
    }

    [[nodiscard]] std::expected<void, api::FsFormatRefusal> requestFormat(
        const platform::ExplicitCommand& command) override;

private:
    storage::FsService& service_;
};

}  // namespace storage_health
