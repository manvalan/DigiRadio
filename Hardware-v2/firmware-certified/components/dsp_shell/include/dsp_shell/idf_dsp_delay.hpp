// uses-cert: stamp-file GOLD 7A7C-1395-B6B7-E4C8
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
// uses-cert: stamp GOLD 18E6-9A3F-C056-51BD
class IdfDspDelay final : public dsp::IDspDelay {
public:
    /// Both seams must outlive the object.
    // uses-cert: stamp GOLD A123-DD9F-5E7E-EB01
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
