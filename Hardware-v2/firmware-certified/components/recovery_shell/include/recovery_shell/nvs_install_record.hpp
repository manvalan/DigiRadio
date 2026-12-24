// uses-cert: stamp-file GOLD 5AA1-2F32-AE94-ED17
/// @file
/// The record of the installation, kept in NVS.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "boot_shell/nvs_blob_store.hpp"
#include "recovery/installer_ports.hpp"

namespace recovery_shell {

/// One blob in the namespace of the installer.
// uses-cert: stamp GOLD AED7-49CE-96AC-6AD4
class NvsInstallRecord final : public recovery::IInstallRecord {
public:
    /// Keeps the record in the store, which must outlive it.
    // uses-cert: stamp GOLD 5470-8FD2-DF94-3D31
    explicit NvsInstallRecord(boot_shell::NvsBlobStore& blobs) noexcept
        : blobs_(blobs)
    {
    }

    /// The record saved last; nothing when there is none that reads.
    [[nodiscard]] std::optional<recovery::InstallRecord> read()
        const override;

    /// Saves the record in place of the earlier one.
    [[nodiscard]] std::expected<void, recovery::RecordError> save(
        const recovery::InstallRecord& record) override;

private:
    [[nodiscard]] static std::optional<recovery::InstallRecord> decode(
        std::span<const std::uint8_t> blob);

    boot_shell::NvsBlobStore& blobs_;
};

}  // namespace recovery_shell
