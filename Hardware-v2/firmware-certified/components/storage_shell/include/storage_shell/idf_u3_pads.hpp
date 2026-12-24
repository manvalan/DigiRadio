// uses-cert: stamp-file GOLD 7875-E4F3-B475-B6E9
/// @file
/// ESP-IDF implementation of the pads of U3. Compiled for the target only.
#pragma once

#include "storage/u3_pads.hpp"

namespace storage_shell {

/// GPIO52-55, which come out of reset as JTAG lines.
// uses-cert: stamp GOLD 919A-E818-E83A-ECE8
class IdfU3Pads final : public storage::IU3Pads {
public:
    /// recoverU3 over an IdfU3BitBang.
    [[nodiscard]] platform::PlatformResult<storage::DoSample>
    recover() override;

    /// gpio_reset_pin on the four pads.
    [[nodiscard]] platform::PlatformStatus release() override;
};

}  // namespace storage_shell
