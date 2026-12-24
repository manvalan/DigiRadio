// uses-cert: stamp-file GOLD 0533-F4CC-B526-85EC
/// @file
/// Blobs of one NVS namespace: every session is closed on every path.

#include "boot_shell/nvs_blob_store.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD C50E-1330-5600-B574
NvsBlobStore::NvsBlobStore(IEspNvsApi& nvs, const char* nameSpace) noexcept
    : nvs_(nvs), nameSpace_(nameSpace)
{
}

/// A namespace that does not exist yet holds no blob: that is not a failure.
// uses-cert: stamp GOLD 93BC-3B83-9DDF-339A
std::expected<std::optional<std::size_t>, BlobError> NvsBlobStore::read(
    const char* key, std::span<std::uint8_t> buffer) const
{
    const auto session = nvs_.open(nameSpace_, NvsAccess::ReadOnly);
    if (!session) {
        if (session.error() == kEspErrNvsNotFound) {
            return std::optional<std::size_t>{};
        }
        return std::unexpected(BlobError::OpenFailed);
    }
    const auto size = nvs_.getBlob(*session, key, buffer);
    nvs_.close(*session);
    if (size) {
        return std::optional<std::size_t>{*size};
    }
    if (size.error() == kEspErrNvsNotFound) {
        return std::optional<std::size_t>{};
    }
    return std::unexpected(size.error() == kEspErrNvsInvalidLength
                               ? BlobError::TooLarge
                               : BlobError::ReadFailed);
}

// uses-cert: stamp GOLD BEB7-46AE-C1FE-D95D
std::expected<void, BlobError> NvsBlobStore::write(
    const char* key, std::span<const std::uint8_t> bytes)
{
    if (!isProductionNamespace(nameSpace_)) {
        return std::unexpected(BlobError::NamespaceNotWritable);
    }
    const auto session = nvs_.open(nameSpace_, NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(BlobError::OpenFailed);
    }
    const auto result = changeKey(*session, nvs_.setBlob(*session, key, bytes));
    nvs_.close(*session);
    return result;
}

/// Removing a key that is not there leaves the namespace as wanted.
// uses-cert: stamp GOLD C8CF-4403-1438-2AF3
std::expected<void, BlobError> NvsBlobStore::erase(const char* key)
{
    if (!isProductionNamespace(nameSpace_)) {
        return std::unexpected(BlobError::NamespaceNotWritable);
    }
    const auto session = nvs_.open(nameSpace_, NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(BlobError::OpenFailed);
    }
    auto erased = nvs_.eraseKey(*session, key);
    if (!erased && erased.error() == kEspErrNvsNotFound) {
        erased = EspResult<void>{};
    }
    const auto result = changeKey(*session, erased);
    nvs_.close(*session);
    return result;
}

/// A change that failed is not committed; one that worked is made durable.
// uses-cert: stamp GOLD EA5A-9431-4E44-C947
std::expected<void, BlobError> NvsBlobStore::changeKey(NvsSessionId session,
                                                       EspResult<void> change)
{
    if (!change) {
        return std::unexpected(BlobError::WriteFailed);
    }
    if (!nvs_.commit(session)) {
        return std::unexpected(BlobError::CommitFailed);
    }
    return {};
}

}  // namespace boot_shell
