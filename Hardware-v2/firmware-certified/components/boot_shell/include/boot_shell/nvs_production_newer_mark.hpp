// uses-cert: stamp-file GOLD B392-8F39-BA65-8414
/// @file
/// The "production network is newer" mark, in the production Wi-Fi
/// namespace.
#pragma once

#include <expected>

#include "boot/production_newer_mark.hpp"
#include "boot_shell/nvs_blob_store.hpp"

namespace boot_shell {

/// Key of the mark in the production namespace.
constexpr char kProductionNewerKey[] = "prod_newer";

/// One byte beside the credentials record, through the blob store of the
/// production namespace. It is written, never erased.
// uses-cert: stamp GOLD 7C30-8D0C-5CFC-BEB6
class NvsProductionNewerMark final : public boot::IProductionNewerMark {
public:
    /// Works through the blob store, which must outlive this one.
    explicit NvsProductionNewerMark(NvsBlobStore& blobs) noexcept;

    /// Yes only for a stored Yes.
    [[nodiscard]] boot::ProductionNewer read() const noexcept override;

    /// Stores and commits Yes.
    [[nodiscard]] std::expected<void, boot::MarkError>
    set() noexcept override;

    /// Stores and commits No.
    [[nodiscard]] std::expected<void, boot::MarkError>
    clear() noexcept override;

private:
    [[nodiscard]] std::expected<void, boot::MarkError> write(
        boot::ProductionNewer newer) noexcept;

    NvsBlobStore& blobs_;
};

}  // namespace boot_shell
