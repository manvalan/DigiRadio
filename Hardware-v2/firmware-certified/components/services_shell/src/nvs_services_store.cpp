// uses-cert: stamp-file GOLD E263-C5DD-5B9D-9613
/// @file
/// The services store: blob-store failures turned into port errors.

#include "svc_shell/nvs_services_store.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 298D-229C-A52C-1F3F
svc::StoreError readErrorOf(boot_shell::BlobError error) noexcept
{
    return error == boot_shell::BlobError::TooLarge
               ? svc::StoreError::TooLarge
               : svc::StoreError::ReadFailed;
}

}  // namespace svc_shell
