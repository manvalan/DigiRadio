// uses-cert: stamp-file GOLD D74E-626C-8BAC-B8E8
/// @file
/// Keeps the UART lines of the BT1058 in step with the analog supply.
#pragma once

#include <cstdint>

#include "bt1058/bt_power_sequencer.hpp"
#include "platform/uart_lines.hpp"

namespace bt1058 {

/// Connects the lines when the supply comes on and releases them when it
/// goes off. A call that fails is counted and made again at the next step.
// uses-cert: stamp GOLD E158-A307-6FDE-0F0B
class BtSerialHookup {
public:
    /// Works on the lines, which start released and must outlive it.
    explicit BtSerialHookup(platform::IUartLines& lines) noexcept;

    /// Connects or releases the lines, as the supply asks.
    void follow(AnalogState analog);

    /// Whether bytes may pass: the supply is on and the lines are connected.
    [[nodiscard]] bool isConnected() const noexcept;

    /// Calls on the lines that failed.
    [[nodiscard]] std::uint32_t failures() const noexcept;

private:
    /// What is known of the lines; Uncertain after a call that failed.
    enum class Hookup { Released, Connected, Uncertain };

    void record(const platform::PlatformStatus& outcome, Hookup reached);

    platform::IUartLines& lines_;
    Hookup state_ = Hookup::Released;
    std::uint32_t failures_ = 0;
};

}  // namespace bt1058
