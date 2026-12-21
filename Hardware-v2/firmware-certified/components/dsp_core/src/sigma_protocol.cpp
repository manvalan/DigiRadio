// uses-cert: stamp-file GOLD 197C-C3C8-6BBD-4B56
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
// uses-cert: stamp GOLD F385-5867-2E68-093A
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

// uses-cert: stamp GOLD B51F-D7B0-43E3-D4FB
std::vector<std::uint8_t> encodeReadResponse(
    std::uint16_t address, std::span<const std::uint8_t> data)
{
    Frame frame = emptyResponse(address, data.size());
    std::ranges::copy(data, frame.begin() + kSigmaHeaderBytes);
    return frame;
}

// uses-cert: stamp GOLD D172-2726-D1B7-8FC0
std::vector<std::uint8_t> encodeReadFailure(
    std::uint16_t address, std::size_t length)
{
    Frame frame = emptyResponse(address, length);
    frame[kSigmaResponseStatusAt] = kSigmaFailure;
    return frame;
}

}  // namespace dsp
