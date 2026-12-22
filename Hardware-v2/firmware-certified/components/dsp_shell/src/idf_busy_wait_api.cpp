// uses-cert: stamp-file GOLD E1E2-99E2-E809-DE35
/// @file
/// ROM forwarder of the spinning wait.

#include "dsp_shell/idf_busy_wait_api.hpp"

#include <cstdint>

#include "esp_rom_sys.h"

namespace dsp_shell {

// uses-cert: stamp GOLD 63FA-CD97-2FA2-F596
void IdfBusyWaitApi::spin(core::Delay<core::us> time)
{
    esp_rom_delay_us(static_cast<std::uint32_t>(time.value()));
}

}  // namespace dsp_shell
