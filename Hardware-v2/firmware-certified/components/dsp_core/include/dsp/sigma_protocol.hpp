// uses-cert: stamp-file GOLD E00F-21F8-D7E9-D11D
/// @file
/// Requests and answers of the SigmaStudio+ TCP/IP protocol. Pure.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>
#include <vector>

namespace dsp {

/// How a write asks to reach the chip.
enum class SigmaWriteMode : std::uint8_t {
    Block,
    Safeload,
};

/// Write request.
// uses-cert: stamp GOLD D06F-0595-785C-2DB6
struct SigmaWrite {
    /// First register or memory address.
    std::uint16_t address;
    /// Chip the client names.
    std::uint8_t chip;
    /// Plain block or safeload.
    SigmaWriteMode mode;
    /// Bytes to write, in wire order.
    std::vector<std::uint8_t> data;
};

/// Read request.
// uses-cert: stamp GOLD FF44-1EDD-360A-7861
struct SigmaRead {
    /// First register or memory address.
    std::uint16_t address;
    /// Chip the client names.
    std::uint8_t chip;
    /// Bytes wanted.
    std::size_t length;
};

/// One complete request.
using SigmaRequest = std::variant<SigmaWrite, SigmaRead>;

/// The response that carries the bytes read at the address.
[[nodiscard]] std::vector<std::uint8_t> encodeReadResponse(
    std::uint16_t address, std::span<const std::uint8_t> data);

/// The response to a read that gave nothing: failure status and `length`
/// zero bytes.
[[nodiscard]] std::vector<std::uint8_t> encodeReadFailure(
    std::uint16_t address, std::size_t length);

}  // namespace dsp
