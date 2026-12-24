// uses-cert: stamp-file GOLD B9E9-3019-75F1-E307
/// @file
/// Construction of the stores of the password of the board.

#include "board_password_stores.hpp"

#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/shell_constants.hpp"

namespace firmware {

/// The writer reads and writes the secret through the same object.
// uses-cert: stamp GOLD B7A1-D2B0-3BB6-5286
BoardPasswordStores::BoardPasswordStores(boot_shell::IEspNvsApi& nvs)
    : recordBlobs(nvs, boot_shell::kBleMaintNamespace),
      records(recordBlobs),
      apBlobs(nvs, boot_shell::kBoardApNamespace),
      apSecret(apBlobs),
      writer(ble_maint::BoardPasswordParts{records, apSecret, apSecret})
{
}

}  // namespace firmware
