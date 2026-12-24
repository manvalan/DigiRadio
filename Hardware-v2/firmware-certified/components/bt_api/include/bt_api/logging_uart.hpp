// uses-cert: stamp-file GOLD 9825-C6AA-E9E6-22CC
/// @file
/// A UART that shows the lines of the module in the log, to measure what it
/// really says.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "bt1058/bt_line_assembler.hpp"
#include "platform/uart_port.hpp"

namespace bt_api {

/// Which way a line went.
enum class BtLineDirection { Sent, Received };

/// Takes one line of the UART of the module, without its line end.
// uses-cert: stamp GOLD 5046-3D96-859E-FA68
class IBtLineLog {
public:
    /// Lets the concrete log release its resources.
    virtual ~IBtLineLog() = default;

    /// Keeps or shows the line; it must not block nor write on flash.
    virtual void record(BtLineDirection direction,
                        std::string_view line) = 0;
};

/// Passes every byte unchanged and records the complete lines. Its memory is
/// bounded as the one of BtLineAssembler. No password goes on this UART.
// uses-cert: stamp GOLD 1710-F3C5-713C-5288
class LoggingUart final : public platform::IUart {
public:
    /// Wraps the UART and records on the log; both outlive it.
    LoggingUart(platform::IUart& inner, IBtLineLog& log) noexcept;

    /// Writes, then records what went out.
    platform::PlatformResult<core::Size<core::bytes>> write(
        std::span<const std::uint8_t> data) override;

    /// Reads, then records what came in.
    platform::PlatformResult<core::Size<core::bytes>> read(
        std::span<std::uint8_t> buffer,
        platform::RxTimeout timeout) override;

private:
    void show(bt1058::BtLineAssembler& lines, BtLineDirection direction,
              std::span<const std::uint8_t> bytes);

    platform::IUart& inner_;
    IBtLineLog& log_;
    bt1058::BtLineAssembler sent_;
    bt1058::BtLineAssembler received_;
};

}  // namespace bt_api
