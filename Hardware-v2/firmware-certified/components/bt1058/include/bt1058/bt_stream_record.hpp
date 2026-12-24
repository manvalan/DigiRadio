// uses-cert: stamp-file GOLD 9A46-FD84-4F7E-9E87
/// @file
/// What the BT1058 tells by itself of its audio stream. Nothing is asked to
/// the module for it.
#pragma once

#include "boot/bt_stream_format.hpp"
#include "bt1058/bt_dsp_clock_view.hpp"
#include "bt1058/bt_event.hpp"

namespace bt1058 {

/// A sample rate of the audio.
using SampleRate = boot::SampleRate;
/// The codec of the A2DP link.
using A2dpCodec = boot::A2dpCodec;
/// The last format the module told.
using BtStreamFormat = boot::BtStreamFormat;

/// Keeps the format of +I2SSR, +A2DPSR and +A2DPENC, and whether +A2DPSTAT=5
/// arrived while the DSP gave no clock. Counts the lines it cannot take, a
/// +PLAYSTAT the board does not read among them.
// uses-cert: stamp GOLD 4A09-8A09-92B5-2890
class BtStreamRecord {
public:
    /// Takes in one event of the module.
    void onEvent(const BtEvent& event) noexcept;

    /// The audio clock of the DSP, as it is for the next events.
    void seeDspClock(DspClock clock) noexcept;

    /// The module was switched off or restarted: forgets what it told.
    void forgetModule() noexcept;

    /// The module restarts: forgets the format, keeps the rest.
    void forgetFormat() noexcept;

    /// What the module told.
    [[nodiscard]] const boot::BtStreamReport& report() const noexcept;

private:
    boot::BtStreamReport report_;
    DspClock clock_ = DspClock::Absent;
};

}  // namespace bt1058
