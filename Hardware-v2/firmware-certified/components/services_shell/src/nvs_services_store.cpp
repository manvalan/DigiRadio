// uses-cert: stamp-file GOLD F91A-9F94-E6C0-8E55
/// @file
/// The services store: blob-store failures turned into port errors.

#include "svc_shell/nvs_services_store.hpp"

#include "boot_shell/nvs_namespaces.hpp"
#include "svc/station_constants.hpp"
#include "svc_shell/services_shell_constants.hpp"

// A full station list must fit the store, or saving it fails only at run
// time (Verifica PR 66, N1).
static_assert(svc::kStationBlobMaxBytes <= svc_shell::kServicesBlobMaxBytes,
              "a full station list must fit the services store");

namespace svc_shell {

// uses-cert: stamp GOLD 298D-229C-A52C-1F3F
svc::StoreError readErrorOf(boot_shell::BlobError error) noexcept
{
    return error == boot_shell::BlobError::TooLarge
               ? svc::StoreError::TooLarge
               : svc::StoreError::ReadFailed;
}

// uses-cert: stamp GOLD 2DEA-9052-D4BF-E5C0
NvsServicesStore::NvsServicesStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kServicesNamespace)
{
}

std::expected<std::optional<std::vector<std::uint8_t>>, svc::StoreError>
// uses-cert: stamp GOLD F932-EC8E-4844-938F
NvsServicesStore::read(const char* key) const
{
    std::vector<std::uint8_t> buffer(kServicesBlobMaxBytes);
    const auto size = blobs_.read(key, buffer);
    if (!size) {
        return std::unexpected(readErrorOf(size.error()));
    }
    if (!*size) {
        return std::nullopt;
    }
    buffer.resize(**size);
    return buffer;
}

// uses-cert: stamp GOLD B82A-BF25-944A-2528
std::expected<void, svc::StoreError> NvsServicesStore::write(
    const char* key, std::span<const std::uint8_t> bytes)
{
    if (bytes.size() > kServicesBlobMaxBytes) {
        return std::unexpected(svc::StoreError::TooLarge);
    }
    if (!blobs_.write(key, bytes)) {
        return std::unexpected(svc::StoreError::WriteFailed);
    }
    return {};
}

}  // namespace svc_shell
