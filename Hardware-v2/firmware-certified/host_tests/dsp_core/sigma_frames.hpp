// uses-cert: stamp-file GOLD 5952-FA78-F6EF-2AF2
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
// uses-cert: stamp GOLD F410-4CD2-B885-FB84
inline void putNumber(
    std::span<std::uint8_t> field, std::size_t value)
{
    for (auto byte = field.rbegin(); byte != field.rend(); ++byte) {
        *byte = static_cast<std::uint8_t>(value);
        value >>= kByteWidth;
    }
}

/// The bytes of a frame given as an array.
// uses-cert: stamp GOLD EC1D-459F-DD99-AC35
inline Frame frameOf(std::span<const std::uint8_t> bytes)
{
    return Frame{bytes.begin(), bytes.end()};
}

/// A write of `size` zero bytes to the address, with matching lengths.
// uses-cert: stamp GOLD 5F47-104A-67BC-B580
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
// uses-cert: stamp GOLD 7216-B805-9A85-E79A
inline Frame safeloadFrame(std::uint16_t address, std::size_t size)
{
    Frame frame = writeFrame(address, size);
    frame[kSigmaSafeloadAt] = 1;
    return frame;
}

/// A read of `size` bytes at the address.
// uses-cert: stamp GOLD 4B5B-774C-806A-6CE2
inline Frame readFrame(std::uint16_t address, std::size_t size)
{
    Frame frame = frameOf(kSigmaReadFrame);
    const std::span bytes{frame};
    putNumber(bytes.subspan(kSigmaReadLengthAt, sizeof(std::uint32_t)), size);
    putNumber(bytes.subspan(kSigmaReadAddressAt, sizeof(address)), address);
    return frame;
}

}  // namespace dsp::test
