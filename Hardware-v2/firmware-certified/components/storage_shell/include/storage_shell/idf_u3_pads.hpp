// uses-cert: stamp-file GOLD 958A-6DAB-1385-422C
/// @file
/// ESP-IDF implementation of the pads of U3. Compiled for the target only.
#pragma once

#include "storage/u3_pads.hpp"

namespace storage_shell {

/// GPIO52-55, which come out of reset as JTAG lines.
// uses-cert: stamp GOLD DB06-4B94-1484-2FA1
class IdfU3Pads final : public storage::IU3Pads {
public:
    [[nodiscard]] platform::PlatformStatus release() override;
};

}  // namespace storage_shell
