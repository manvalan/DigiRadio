// uses-cert: stamp-file GOLD 1947-C318-E571-A3BB
/// @file
/// The services store: blob-store failures turned into port errors.

#include "svc_shell/nvs_services_store.hpp"

#include "boot_shell/nvs_namespaces.hpp"
#include "svc_shell/services_shell_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 298D-229C-A52C-1F3F
svc::StoreError readErrorOf(boot_shell::BlobError error) noexcept
{
    return error == boot_shell::BlobError::TooLarge
               ? svc::StoreError::TooLarge
               : svc::StoreError::ReadFailed;
}

// uses-cert: stamp GOLD F8F9-41D6-941E-202D
NvsServicesStore::NvsServicesStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kServicesNamespace)
{
}

std::expected<std::optional<std::vector<std::uint8_t>>, svc::StoreError>
// uses-cert: stamp GOLD 5A0D-DCC6-616C-55EA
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

}  // namespace svc_shell
