// uses-cert: stamp-file GOLD C63A-8B50-CDAD-532E
/// @file
/// ESP-IDF implementation of the spinning wait. Compiled for the target only.
#pragma once

#include "dsp_shell/busy_wait_api.hpp"

namespace dsp_shell {

/// Forwards the wait to the ROM.
// uses-cert: stamp GOLD 1EE8-61E5-BA73-10B4
class IdfBusyWaitApi final : public IBusyWaitApi {
public:
    /// Returns after at least this time; for waits of a few milliseconds.
    void spin(core::Delay<core::us> time) override;
};

}  // namespace dsp_shell
