// uses-cert: stamp-file GOLD 8A8B-3D65-BAAC-C5AE
/// @file
/// Recovery of U3 and reset of its four pads.
#include "storage_shell/idf_u3_pads.hpp"

#include "driver/gpio.h"

#include "platform/board_constants.hpp"
#include "storage/u3_recovery.hpp"
#include "storage_shell/idf_u3_bit_bang.hpp"
#include "storage_shell/idf_status.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD CC5B-4AB5-295E-331A
platform::PlatformResult<storage::DoSample> IdfU3Pads::recover()
{
    IdfU3BitBang pins;
    return storage::recoverU3(pins);
}

// uses-cert: stamp GOLD 7E25-984E-7A84-F53D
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
