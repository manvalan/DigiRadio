// uses-cert: stamp-file GOLD F954-F967-CE49-220D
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
// uses-cert: stamp GOLD 72E9-92E3-08DF-3F89
class NvsInstallRecord final : public recovery::IInstallRecord {
public:
    /// Keeps the record in the store, which must outlive it.
    // uses-cert: stamp GOLD 8C08-97CB-C3E7-DFD6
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
    [[nodiscard]] static std::optional<recovery::OldImage> decodeOld(
        std::span<const std::uint8_t> blob);
    static void encodeOld(const recovery::OldImage& old,
                          std::span<std::uint8_t> blob);

    boot_shell::NvsBlobStore& blobs_;
};

}  // namespace recovery_shell
