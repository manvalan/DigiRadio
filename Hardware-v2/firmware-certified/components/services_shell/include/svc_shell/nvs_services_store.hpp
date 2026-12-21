// uses-cert: stamp-file GOLD 440C-7E1C-64B1-6E6C
/// @file
/// The key-value port of the services over NVS. It reuses the blob store of
/// the boot shell, in the namespace of the services only.
#pragma once

#include "boot_shell/nvs_blob_store.hpp"
#include "svc/key_value_store.hpp"

namespace svc_shell {

/// The port error that a failed blob read stands for.
[[nodiscard]] svc::StoreError readErrorOf(boot_shell::BlobError error) noexcept;

}  // namespace svc_shell
