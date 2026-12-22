// uses-cert: stamp-file GOLD EA55-E6E5-BC74-FF84
/// @file
/// Byte layout of the SigmaStudio+ TCP/IP protocol, as the legacy bridge
/// spoke it (firmware/main/sigma_bridge.cpp at da6594af, cited as "legacy"
/// with line numbers). Numbers are big-endian. Offsets count from the
/// command byte. Values only: no function lives here.
///
/// Write:    command, safeload, channel, total[4], chip, length[4],
///           address[2], data (legacy 42-43, 113-119).
/// Read:     command, total[4], chip, length[4], address[2], reserved[2]
///           (legacy 44-45, 140-145, 160).
/// Response: command, total[4], chip, length[4], address[2], status,
///           reserved, data (legacy 151-161).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/dsp_constants.hpp"

namespace dsp {

/// Command bytes (legacy 39-41).
constexpr std::uint8_t kSigmaWriteCommand = 0x09;
constexpr std::uint8_t kSigmaReadCommand = 0x0A;
constexpr std::uint8_t kSigmaResponseCommand = 0x0B;

/// Bytes of every header, the command included (legacy 43, 45).
constexpr std::size_t kSigmaHeaderBytes = 14;

/// Width of the total and data length fields.
constexpr std::size_t kSigmaLengthBytes = 4;

/// Fields of a write request. Byte 2, the channel, is not used.
constexpr std::size_t kSigmaWriteSafeloadAt = 1;
constexpr std::size_t kSigmaWriteTotalAt = 3;
constexpr std::size_t kSigmaWriteChipAt = 7;
constexpr std::size_t kSigmaWriteLengthAt = 8;
constexpr std::size_t kSigmaWriteAddressAt = 12;

/// Fields of a read request. Its total length is not used.
constexpr std::size_t kSigmaReadChipAt = 5;
constexpr std::size_t kSigmaReadLengthAt = 6;
constexpr std::size_t kSigmaReadAddressAt = 10;

/// Fields of a read response.
constexpr std::size_t kSigmaResponseTotalAt = 1;
constexpr std::size_t kSigmaResponseChipAt = 5;
constexpr std::size_t kSigmaResponseLengthAt = 6;
constexpr std::size_t kSigmaResponseAddressAt = 10;
constexpr std::size_t kSigmaResponseStatusAt = 12;

/// Status byte of a response (legacy 161).
constexpr std::uint8_t kSigmaSuccess = 0;
constexpr std::uint8_t kSigmaFailure = 1;

/// Largest data of one message. It is larger than one SPI block: the bridge
/// splits it. The largest block of program v5 has 60448 bytes.
constexpr std::size_t kSigmaMaxMessageBytes = 65536;

/// Largest chunk read from the socket at once.
constexpr std::size_t kSigmaReceiveBytes = 4096;

/// Bytes the parser holds at most: one largest frame not yet complete and
/// one chunk.
constexpr std::size_t kSigmaBufferBytes =
    kSigmaHeaderBytes + kSigmaMaxMessageBytes + kSigmaReceiveBytes;

/// Registers of the pins of the DSP master port (MP0 to MP3), no write of a
/// bridge client may reach them: they are on the path to the EEPROM. The
/// addresses still await confirmation on the data sheet.
constexpr std::uint16_t kSigmaMasterPinsFirst = 0xF510;
constexpr std::uint16_t kSigmaMasterPinsEnd = 0xF514;

/// Writes that start at these registers are followed by a wait: soft reset,
/// hibernate, core start and PLL enable (legacy 46-50).
constexpr std::array<std::uint16_t, 4> kSigmaSlowRegisters = {
    kRegSoftReset, kRegHibernate, kRegStartCore, kRegPllEnable};

/// That wait (legacy 51).
constexpr std::uint32_t kSigmaSlowRegisterMs = 100;

}  // namespace dsp
