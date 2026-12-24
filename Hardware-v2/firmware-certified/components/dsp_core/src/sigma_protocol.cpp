// uses-cert: stamp-file GOLD C5E1-E9B9-B830-D6C1
/// @file
/// Encoding of the SigmaStudio+ read responses. The chip byte is the DSP's:
/// the bridge serves no other.

#include "dsp/sigma_protocol.hpp"

#include <algorithm>

#include "dsp/big_endian.hpp"
#include "dsp/sigma_constants.hpp"

namespace dsp {

namespace {

using Frame = std::vector<std::uint8_t>;

/// A response of `length` data bytes, all zero, with its header filled in
/// and success as status.
// uses-cert: stamp GOLD D8BA-F122-DB2E-B368
Frame emptyResponse(std::uint16_t address, std::size_t length)
{
    Frame frame(kSigmaHeaderBytes + length);
    const std::span bytes{frame};
    frame.front() = kSigmaResponseCommand;
    writeBigEndian(bytes.subspan(kSigmaResponseTotalAt, kSigmaLengthBytes),
        static_cast<std::uint32_t>(frame.size()));
    frame[kSigmaResponseChipAt] = kChipAddress;
    writeBigEndian(bytes.subspan(kSigmaResponseLengthAt, kSigmaLengthBytes),
        static_cast<std::uint32_t>(length));
    writeBigEndian(
        bytes.subspan(kSigmaResponseAddressAt, sizeof(address)), address);
    frame[kSigmaResponseStatusAt] = kSigmaSuccess;
    return frame;
}

}  // namespace

// uses-cert: stamp GOLD 2B73-E1F7-D684-E506
std::vector<std::uint8_t> encodeReadResponse(
    std::uint16_t address, std::span<const std::uint8_t> data)
{
    Frame frame = emptyResponse(address, data.size());
    std::ranges::copy(data, frame.begin() + kSigmaHeaderBytes);
    return frame;
}

// uses-cert: stamp GOLD 9A4A-252E-3908-056D
std::vector<std::uint8_t> encodeReadFailure(
    std::uint16_t address, std::size_t length)
{
    Frame frame = emptyResponse(address, length);
    frame[kSigmaResponseStatusAt] = kSigmaFailure;
    return frame;
}

}  // namespace dsp
