// uses-cert: stamp-file GOLD 7F9B-C7D6-A291-2609
/// @file
/// Byte blobs in one NVS namespace of the production. It reads any namespace
/// but writes and erases keys only in the namespaces of the production, and
/// never a whole namespace.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "boot_shell/esp_nvs_api.hpp"

namespace boot_shell {

/// Why a blob operation failed.
enum class BlobError {
    /// The namespace is not one the production may write.
    NamespaceNotWritable,
    /// The namespace could not be opened.
    OpenFailed,
    /// The key could not be read.
    ReadFailed,
    /// The stored blob is longer than the buffer.
    TooLarge,
    /// The key could not be stored or erased.
    WriteFailed,
    /// The change was made but could not be made durable.
    CommitFailed,
};

/// Blobs of one namespace, through the NVS seam.
// uses-cert: stamp GOLD 9189-A103-28AA-05EA
class NvsBlobStore final {
public:
    /// Works in the namespace, which must outlive the store; the seam too.
    NvsBlobStore(IEspNvsApi& nvs, const char* nameSpace) noexcept;

    /// Reads the blob into the buffer and returns its size, or nothing when
    /// the key (or the namespace) holds none.
    [[nodiscard]] std::expected<std::optional<std::size_t>, BlobError> read(
        const char* key, std::span<std::uint8_t> buffer) const;

    /// Stores the blob and makes it durable. The previous value stays when
    /// the store or the commit fails. Refused outside the production list.
    [[nodiscard]] std::expected<void, BlobError> write(
        const char* key, std::span<const std::uint8_t> bytes);

    /// Removes the key, and nothing else. A missing key is not an error.
    /// Refused outside the production list.
    [[nodiscard]] std::expected<void, BlobError> erase(const char* key);

private:
    [[nodiscard]] std::expected<void, BlobError> changeKey(
        NvsSessionId session, EspResult<void> change);

    IEspNvsApi& nvs_;
    const char* nameSpace_;
};

}  // namespace boot_shell
