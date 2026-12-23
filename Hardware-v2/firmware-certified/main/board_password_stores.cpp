// uses-cert: stamp-file GOLD 6C01-13D6-463A-5808
/// @file
/// Construction of the stores of the password of the board.

#include "board_password_stores.hpp"

#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/shell_constants.hpp"

namespace firmware {

/// The writer reads and writes the secret through the same object.
// uses-cert: stamp GOLD 4D8F-DF80-774C-B0B6
BoardPasswordStores::BoardPasswordStores(boot_shell::IEspNvsApi& nvs)
    : recordBlobs(nvs, boot_shell::kBleMaintNamespace),
      records(recordBlobs),
      apBlobs(nvs, boot_shell::kBoardApNamespace),
      apSecret(apBlobs),
      writer(ble_maint::BoardPasswordParts{records, apSecret, apSecret})
{
}

}  // namespace firmware
