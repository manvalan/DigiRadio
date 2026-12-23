// uses-cert: stamp-file GOLD 287C-55FF-88C4-8311
/// @file
/// Reset of the four pads of U3.
#include "storage_shell/idf_u3_pads.hpp"

#include "driver/gpio.h"

#include "platform/board_constants.hpp"
#include "storage_shell/idf_status.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 2E8B-DBC4-F457-BF5B
platform::PlatformStatus IdfU3Pads::release()
{
    for (const core::GpioNumber pad :
         {platform::kPinExtFlashCs, platform::kPinExtFlashSclk,
          platform::kPinExtFlashMosi, platform::kPinExtFlashMiso}) {
        const auto reset = idfStatus(
            gpio_reset_pin(static_cast<gpio_num_t>(pad.value())));
        if (!reset) {
            return reset;
        }
    }
    return {};
}

}  // namespace storage_shell
