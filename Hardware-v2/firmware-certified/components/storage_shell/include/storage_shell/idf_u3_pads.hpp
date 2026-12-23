// uses-cert: stamp-file GOLD 67A8-CBE1-EEEE-65DA
/// @file
/// ESP-IDF implementation of the pads of U3. Compiled for the target only.
#pragma once

#include "storage/u3_pads.hpp"

namespace storage_shell {

/// GPIO52-55, which come out of reset as JTAG lines.
// uses-cert: stamp GOLD 009C-67D8-60EA-C6CF
class IdfU3Pads final : public storage::IU3Pads {
public:
    /// recoverU3 over an IdfU3BitBang.
    [[nodiscard]] platform::PlatformResult<storage::DoSample>
    recover() override;

    /// gpio_reset_pin on the four pads.
    [[nodiscard]] platform::PlatformStatus release() override;
};

}  // namespace storage_shell
