// uses-cert: stamp-file GOLD 2C37-7D4C-2966-5DEC
/// @file
/// The restart into the ROM download of the ESP32-S31.
#include "usb_shell/rom_download_reboot.hpp"

#include "esp_rom_sys.h"
#include "soc/lp_system_reg.h"
#include "soc/soc.h"

namespace usb_shell {

/// The bit and the reset of PR arduino-esp32 #12957, the only known way
/// on the S31; the ROM is expected to clear the bit (condition 5).
// uses-cert: stamp GOLD 8555-1A1F-EFDD-3A97
void RomDownloadReboot::enter()
{
    REG_SET_BIT(LP_SYSTEM_REG_SYS_CTRL_REG, LP_SYSTEM_REG_FORCE_DOWNLOAD_BOOT);
    esp_rom_software_reset_system();
}

}  // namespace usb_shell
