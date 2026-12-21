// uses-cert: stamp-file GOLD A689-388A-0E22-619E
/// @file
/// Blobs of one NVS namespace: every session is closed on every path.

#include "boot_shell/nvs_blob_store.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 36FE-3334-309E-13EB
NvsBlobStore::NvsBlobStore(IEspNvsApi& nvs, const char* nameSpace) noexcept
    : nvs_(nvs), nameSpace_(nameSpace)
{
}

/// A namespace that does not exist yet holds no blob: that is not a failure.
// uses-cert: stamp GOLD 6B22-D3E2-BD58-BF38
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

// uses-cert: stamp GOLD 5988-73F9-76BA-6505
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
// uses-cert: stamp GOLD F910-347C-B746-1D67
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
// uses-cert: stamp GOLD 5671-4C22-C8E8-1EE5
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
