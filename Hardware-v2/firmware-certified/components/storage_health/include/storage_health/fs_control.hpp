// uses-cert: stamp-file GOLD 2C3A-FB08-0E36-0AF9
/// @file
/// The HTTP format port over the filesystem service.
#pragma once

#include "api/fs_control.hpp"
#include "storage/fs_service.hpp"

namespace storage_health {

/// api::IFsControl over FsService.
// uses-cert: stamp GOLD 7C77-1C66-D12C-42F3
class FsControl final : public api::IFsControl {
public:
    /// Asks the service, which must outlive this object.
    // uses-cert: stamp GOLD 818A-DB73-7EE0-4ECA
    explicit FsControl(storage::FsService& service) noexcept
        : service_{service}
    {
    }

    [[nodiscard]] std::expected<void, api::PortFailure> requestFormat(
        const platform::ExplicitCommand& command) override;

private:
    storage::FsService& service_;
};

}  // namespace storage_health
