// uses-cert: stamp-file GOLD 673F-5F3D-DE0A-2E73
/// @file
/// ESP-IDF implementation of the spinning wait. Compiled for the target only.
#pragma once

#include "dsp_shell/busy_wait_api.hpp"

namespace dsp_shell {

/// Forwards the wait to the ROM.
// uses-cert: stamp GOLD E784-DD65-27BE-349D
class IdfBusyWaitApi final : public IBusyWaitApi {
public:
    /// Returns after at least this time; for waits of a few milliseconds.
    void spin(core::Delay<core::us> time) override;
};

}  // namespace dsp_shell
