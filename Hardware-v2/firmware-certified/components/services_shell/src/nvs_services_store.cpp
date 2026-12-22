// uses-cert: stamp-file GOLD CD07-942B-A6AA-673F
/// @file
/// The services store: blob-store failures turned into port errors.

#include "svc_shell/nvs_services_store.hpp"

#include "boot_shell/nvs_namespaces.hpp"
#include "svc/station_constants.hpp"
#include "svc_shell/services_shell_constants.hpp"

// A full station list must fit the store, or saving it fails only at run
// time (Verifica PR 66, N1).
static_assert(svc::kStationBlobMaxBytes <=
                  static_cast<std::size_t>(
                      svc_shell::kServicesBlobMaxBytes.value()),
              "a full station list must fit the services store");

namespace svc_shell {

// uses-cert: stamp GOLD 298D-229C-A52C-1F3F
svc::StoreError readErrorOf(boot_shell::BlobError error) noexcept
{
    return error == boot_shell::BlobError::TooLarge
               ? svc::StoreError::TooLarge
               : svc::StoreError::ReadFailed;
}

// uses-cert: stamp GOLD 468F-094B-3A37-4688
const char* nvsKeyOf(svc::StoreKey key) noexcept
{
    return kServicesNvsKeys[static_cast<std::size_t>(key)];
}

// uses-cert: stamp GOLD 4F82-6204-06D7-4A25
NvsServicesStore::NvsServicesStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kServicesNamespace)
{
}

std::expected<std::optional<std::vector<std::uint8_t>>, svc::StoreError>
// uses-cert: stamp GOLD D897-BA35-CA7A-9F45
NvsServicesStore::read(svc::StoreKey key) const
{
    std::vector<std::uint8_t> buffer(
        static_cast<std::size_t>(kServicesBlobMaxBytes.value()));
    const auto size = blobs_.read(nvsKeyOf(key), buffer);
    if (!size) {
        return std::unexpected(readErrorOf(size.error()));
    }
    if (!*size) {
        return std::nullopt;
    }
    buffer.resize(**size);
    return buffer;
}

// uses-cert: stamp GOLD 4DA3-5AE6-DCAD-D099
std::expected<void, svc::StoreError> NvsServicesStore::write(
    svc::StoreKey key, std::span<const std::uint8_t> bytes)
{
    if (bytes.size() >
        static_cast<std::size_t>(kServicesBlobMaxBytes.value())) {
        return std::unexpected(svc::StoreError::TooLarge);
    }
    if (!blobs_.write(nvsKeyOf(key), bytes)) {
        return std::unexpected(svc::StoreError::WriteFailed);
    }
    return {};
}

}  // namespace svc_shell
