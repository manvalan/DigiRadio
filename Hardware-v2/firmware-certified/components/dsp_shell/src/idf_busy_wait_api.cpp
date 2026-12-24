// uses-cert: stamp-file GOLD B07A-8E17-B7F4-F781
/// @file
/// ROM forwarder of the spinning wait.

#include "dsp_shell/idf_busy_wait_api.hpp"

#include <cstdint>

#include "esp_rom_sys.h"

namespace dsp_shell {

// uses-cert: stamp GOLD 1FAB-1035-CFE0-DA11
void IdfBusyWaitApi::spin(core::Delay<core::us> time)
{
    esp_rom_delay_us(static_cast<std::uint32_t>(time.value()));
}

}  // namespace dsp_shell
