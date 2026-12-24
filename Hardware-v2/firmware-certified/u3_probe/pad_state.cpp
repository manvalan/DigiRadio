// uses-cert: stamp-file GOLD 28A5-49AA-4F75-1271
/// @file
/// IO_MUX and GPIO matrix, read only.
#include "pad_state.hpp"

#include "hal/gpio_ll.h"
#include "platform/board_constants.hpp"
#include "soc/io_mux_reg.h"

namespace u3probe {

// The register read below is the one of GPIO55.
static_assert(platform::kPinExtFlashMiso.value() ==
              static_cast<int>(GPIO_NUM_55));

// uses-cert: stamp GOLD BEFA-56C9-6410-E7DA
PadState readPadState(std::uint32_t inputSignal) noexcept
{
    const std::uint32_t mux = REG_READ(IO_MUX_GPIO55_REG);
    return PadState{
        static_cast<std::uint8_t>((mux >> MCU_SEL_S) & MCU_SEL_V),
        (mux & FUN_IE) != 0, (mux & FUN_PU) != 0, (mux & FUN_PD) != 0,
        gpio_ll_get_in_signal_connected_io(&GPIO, inputSignal)};
}

}  // namespace u3probe
