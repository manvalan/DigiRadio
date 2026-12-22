// uses-cert: stamp-file GOLD 3804-F75E-9FB2-D249
/// @file
/// Waits of the DSP code, never shorter than asked.
#pragma once

#include <cstdint>

#include "dsp/dsp_delay.hpp"
#include "dsp_shell/busy_wait_api.hpp"
#include "radio_shell/radio_delay.hpp"

namespace dsp_shell {

/// Below kBusyWaitBelow it spins; from there on it sleeps in whole ticks,
/// with the rounding of the radio delay.
// uses-cert: stamp GOLD C478-904B-376A-D6F9
class IdfDspDelay final : public dsp::IDspDelay {
public:
    /// Both seams must outlive the object.
    // uses-cert: stamp GOLD 6FAB-F54A-22E8-07E6
    IdfDspDelay(radio_shell::IRtosTickApi& rtos, IBusyWaitApi& busy) noexcept
        : sleep_(rtos), busy_(busy) {}

    /// Blocks for at least the given number of milliseconds.
    void waitMs(std::uint32_t milliseconds) override;

    /// Blocks for at least the given time.
    void wait(core::Delay<core::us> time) override;

private:
    radio_shell::RadioDelay sleep_;
    IBusyWaitApi& busy_;
};

}  // namespace dsp_shell
