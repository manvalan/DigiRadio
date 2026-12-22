// uses-cert: stamp-file GOLD 6FBE-1A6A-FA2B-2293
/// @file
/// Values that the bus tests use. The tests name every number here, so that
/// no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/unit_ranges.hpp"
#include "platform/uart_lines.hpp"

namespace platform_test {

/// I2C address of the device that the tests put on the bus.
constexpr core::I2cAddress kPresentAddress =
    core::I2cAddress::fixed(core::Id<core::I2cAddressTag>{0x36});
/// I2C address that no device answers in the tests.
constexpr core::I2cAddress kAbsentAddress =
    core::I2cAddress::fixed(core::Id<core::I2cAddressTag>{0x3C});
/// Register number of the register that the tests fill.
constexpr std::uint8_t kRegisterFirst = 0x10;
/// Register number of a second register, to show registers stay apart.
constexpr std::uint8_t kRegisterSecond = 0x11;
/// First byte of the value stored in a register.
constexpr std::uint8_t kValueFirst = 0xA5;
/// Second byte of the value stored in a register.
constexpr std::uint8_t kValueSecond = 0x5A;
/// Third byte of the value stored in a register.
constexpr std::uint8_t kValueThird = 0xC3;
/// Number of bytes in the value stored in a register.
constexpr std::size_t kValueLength = 3;
/// Reply buffer that is smaller than the stored value.
constexpr std::size_t kShortBufferLength = 2;
/// Timeout that every transfer in the tests passes to the bus.
constexpr std::uint32_t kTestTimeoutMs = 20;
/// Default I2C timeout that the tests expect the constants header to give.
constexpr std::uint32_t kExpectedDefaultTimeoutMs = 50;

/// First byte scripted as the reply of the SPI device.
constexpr std::uint8_t kReplyFirst = 0x7E;
/// Second byte scripted as the reply of the SPI device.
constexpr std::uint8_t kReplySecond = 0x81;
/// Third byte scripted as the reply of the SPI device.
constexpr std::uint8_t kReplyThird = 0x42;

/// First byte that the UART receives in the tests.
constexpr std::uint8_t kUartByteA = 0x41;
/// Second byte that the UART receives in the tests.
constexpr std::uint8_t kUartByteB = 0x42;
/// Third byte that the UART receives in the tests.
constexpr std::uint8_t kUartByteC = 0x43;
/// Size of a buffer that is larger than the bytes queued in the UART.
constexpr std::size_t kLargeBufferLength = 4;


/// GPIO of the transmit line of the test UART link.
constexpr platform::GpioNumber kLinkTx{11};
/// GPIO of the receive line of the test UART link.
constexpr platform::GpioNumber kLinkRx{10};
/// Speed of the test UART link.
constexpr platform::BaudRate kLinkBaud{115200};
/// Receive buffer of the test UART link.
constexpr platform::ByteCount kLinkRxBuffer{4096};

}  // namespace platform_test
