// uses-cert: stamp-file GOLD 0AAE-192D-BD83-E0FB
/// @file
/// Incremental parser of the SigmaStudio+ requests.

#include "dsp/sigma_parser.hpp"

#include <cstddef>

#include "dsp/big_endian.hpp"
#include "dsp/sigma_constants.hpp"

namespace dsp {

namespace {

using Bytes = std::span<const std::uint8_t>;
/// Size of the frame at the front; nothing while more bytes are needed.
using FrameSize = std::expected<std::optional<std::size_t>, DspError>;

// uses-cert: stamp GOLD A1E1-A3B5-A2BD-9888
std::size_t lengthAt(Bytes frame, std::size_t offset)
{
    return readBigEndian(frame.subspan(offset, kSigmaLengthBytes));
}

// uses-cert: stamp GOLD 5637-40E6-F242-2191
std::uint16_t addressAt(Bytes frame, std::size_t offset)
{
    return static_cast<std::uint16_t>(
        readBigEndian(frame.subspan(offset, sizeof(std::uint16_t))));
}

// uses-cert: stamp GOLD 5E5A-ACBD-ED92-5887
bool isDataLength(std::size_t length)
{
    return length > 0 && length <= kSigmaMaxMessageBytes;
}

/// Size of a write whose header is complete. Its total length must be that
/// of the header and the data.
// uses-cert: stamp GOLD AEF5-B5C0-C7F5-8B5C
FrameSize writeSize(Bytes header)
{
    const std::size_t data = lengthAt(header, kSigmaWriteLengthAt);
    const std::size_t size = kSigmaHeaderBytes + data;
    if (!isDataLength(data)
        || lengthAt(header, kSigmaWriteTotalAt) != size) {
        return std::unexpected(DspError::BadArgument);
    }
    return size;
}

/// Size of a read whose header is complete. Its total length is ignored, as
/// by the legacy bridge.
// uses-cert: stamp GOLD D806-919E-447D-75B5
FrameSize readSize(Bytes header)
{
    if (!isDataLength(lengthAt(header, kSigmaReadLengthAt))) {
        return std::unexpected(DspError::BadArgument);
    }
    return kSigmaHeaderBytes;
}

// uses-cert: stamp GOLD 64B8-F548-C531-96E8
bool isCommand(std::uint8_t command)
{
    return command == kSigmaWriteCommand || command == kSigmaReadCommand;
}

/// Judges the frame at the front from as many bytes as there are.
// uses-cert: stamp GOLD C29B-FDAD-E155-6A72
FrameSize frontSize(Bytes bytes)
{
    if (!bytes.empty() && !isCommand(bytes.front())) {
        return std::unexpected(DspError::BadArgument);
    }
    if (bytes.size() < kSigmaHeaderBytes) {
        return std::nullopt;
    }
    const FrameSize size = bytes.front() == kSigmaWriteCommand
        ? writeSize(bytes) : readSize(bytes);
    if (size && *size > bytes.size()) {
        return std::nullopt;
    }
    return size;
}

// uses-cert: stamp GOLD AAF0-CB81-C163-919C
SigmaRequest decodeWrite(Bytes frame)
{
    const Bytes data = frame.subspan(kSigmaHeaderBytes);
    return SigmaWrite{addressAt(frame, kSigmaWriteAddressAt),
        frame[kSigmaWriteChipAt],
        frame[kSigmaWriteSafeloadAt] == 0 ? SigmaWriteMode::Block
                                          : SigmaWriteMode::Safeload,
        {data.begin(), data.end()}};
}

// uses-cert: stamp GOLD 4EB2-1912-148A-A429
SigmaRequest decodeRead(Bytes frame)
{
    return SigmaRead{addressAt(frame, kSigmaReadAddressAt),
        frame[kSigmaReadChipAt], lengthAt(frame, kSigmaReadLengthAt)};
}

}  // namespace

// uses-cert: stamp GOLD 7D5D-D3E4-AA06-6450
std::expected<void, DspError> SigmaFrameParser::feed(Bytes chunk)
{
    if (chunk.size() > kSigmaBufferBytes - pending_.size()) {
        refuse();
    }
    if (!refused_) {
        pending_.reserve(kSigmaBufferBytes);
        pending_.insert(pending_.end(), chunk.begin(), chunk.end());
        checkFront();
    }
    return status();
}

// uses-cert: stamp GOLD 6C4D-8132-586E-D545
std::optional<SigmaRequest> SigmaFrameParser::next() const
{
    const FrameSize size = frontSize(pending_);
    if (!size || !*size) {
        return std::nullopt;
    }
    const Bytes frame = Bytes{pending_}.first(**size);
    return frame.front() == kSigmaWriteCommand ? decodeWrite(frame)
                                               : decodeRead(frame);
}

// uses-cert: stamp GOLD CF87-DF8B-618B-7599
void SigmaFrameParser::drop()
{
    const FrameSize size = frontSize(pending_);
    if (size && *size) {
        pending_.erase(pending_.begin(),
            pending_.begin() + static_cast<std::ptrdiff_t>(**size));
        checkFront();
    }
}

// uses-cert: stamp GOLD AC4B-9500-FEAA-91C9
std::expected<void, DspError> SigmaFrameParser::status() const
{
    if (refused_) {
        return std::unexpected(DspError::BadArgument);
    }
    return {};
}

// uses-cert: stamp GOLD 2B06-5D30-DCAC-A6AA
void SigmaFrameParser::reset()
{
    pending_.clear();
    refused_ = false;
}

// uses-cert: stamp GOLD 3177-76C4-3309-AF66
void SigmaFrameParser::checkFront()
{
    if (!frontSize(pending_)) {
        refuse();
    }
}

// uses-cert: stamp GOLD BE23-D773-1AF0-CC31
void SigmaFrameParser::refuse()
{
    pending_.clear();
    refused_ = true;
}

}  // namespace dsp
