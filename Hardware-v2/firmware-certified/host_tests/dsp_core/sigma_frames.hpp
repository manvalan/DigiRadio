// uses-cert: stamp-file GOLD 464D-00E3-D244-5ACF
/// @file
/// Builds SigmaStudio+ frames for the bridge tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "dsp_test_constants.hpp"

namespace dsp::test {

using Frame = std::vector<std::uint8_t>;

/// Puts a number into the frame, high byte first, over `width` bytes.
// uses-cert: stamp GOLD C1B8-8BFF-BB17-D7FE
inline void putNumber(
    std::span<std::uint8_t> field, std::size_t value)
{
    for (auto byte = field.rbegin(); byte != field.rend(); ++byte) {
        *byte = static_cast<std::uint8_t>(value);
        value >>= kByteWidth;
    }
}

/// The bytes of a frame given as an array.
// uses-cert: stamp GOLD 3FFA-37AD-E86A-7211
inline Frame frameOf(std::span<const std::uint8_t> bytes)
{
    return Frame{bytes.begin(), bytes.end()};
}

/// A write of `size` zero bytes to the address, with matching lengths.
// uses-cert: stamp GOLD 2141-A9E6-B510-C4C1
inline Frame writeFrame(std::uint16_t address, std::size_t size)
{
    Frame frame = frameOf(std::span{kSigmaWriteFrame}.first(kSigmaHeaderSize));
    frame.resize(kSigmaHeaderSize + size);
    const std::span bytes{frame};
    putNumber(bytes.subspan(kSigmaWriteTotalAt, sizeof(std::uint32_t)),
        frame.size());
    putNumber(bytes.subspan(kSigmaWriteLengthAt, sizeof(std::uint32_t)), size);
    putNumber(bytes.subspan(kSigmaWriteAddressAt, sizeof(address)), address);
    return frame;
}

/// The same write, asking for safeload.
// uses-cert: stamp GOLD 95C0-8696-AF50-A73A
inline Frame safeloadFrame(std::uint16_t address, std::size_t size)
{
    Frame frame = writeFrame(address, size);
    frame[kSigmaSafeloadAt] = 1;
    return frame;
}

/// A read of `size` bytes at the address.
// uses-cert: stamp GOLD C625-DECA-1E59-B53A
inline Frame readFrame(std::uint16_t address, std::size_t size)
{
    Frame frame = frameOf(kSigmaReadFrame);
    const std::span bytes{frame};
    putNumber(bytes.subspan(kSigmaReadLengthAt, sizeof(std::uint32_t)), size);
    putNumber(bytes.subspan(kSigmaReadAddressAt, sizeof(address)), address);
    return frame;
}

}  // namespace dsp::test
