// uses-cert: stamp-file GOLD D7C6-E281-A741-F26E
/// @file
/// Recovery of U3 and reset of its four pads.
#include "storage_shell/idf_u3_pads.hpp"

#include "driver/gpio.h"

#include "platform/board_constants.hpp"
#include "storage/u3_recovery.hpp"
#include "storage_shell/idf_u3_bit_bang.hpp"
#include "storage_shell/idf_status.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD E274-1FEF-56D3-E1B6
platform::PlatformResult<storage::DoSample> IdfU3Pads::recover()
{
    IdfU3BitBang pins;
    return storage::recoverU3(pins);
}

// uses-cert: stamp GOLD 557D-861B-8B5D-9B74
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
