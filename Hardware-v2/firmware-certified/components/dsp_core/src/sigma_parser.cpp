// uses-cert: stamp-file GOLD 906B-D6DD-9001-A5B1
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

// uses-cert: stamp GOLD 956B-57E0-0089-4E37
std::size_t lengthAt(Bytes frame, std::size_t offset)
{
    return readBigEndian(frame.subspan(offset, kSigmaLengthBytes));
}

// uses-cert: stamp GOLD 1E87-2ACB-5204-CEC1
std::uint16_t addressAt(Bytes frame, std::size_t offset)
{
    return static_cast<std::uint16_t>(
        readBigEndian(frame.subspan(offset, sizeof(std::uint16_t))));
}

// uses-cert: stamp GOLD 0CFA-CD48-22C5-22EF
bool isDataLength(std::size_t length)
{
    return length > 0 && length <= kSigmaMaxMessageBytes;
}

/// Size of a write whose header is complete. Its total length must be that
/// of the header and the data.
// uses-cert: stamp GOLD EB4F-7C0F-2162-165C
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
// uses-cert: stamp GOLD AEC5-36D2-E33D-B048
FrameSize readSize(Bytes header)
{
    if (!isDataLength(lengthAt(header, kSigmaReadLengthAt))) {
        return std::unexpected(DspError::BadArgument);
    }
    return kSigmaHeaderBytes;
}

// uses-cert: stamp GOLD 4631-4B05-20DE-C31F
bool isCommand(std::uint8_t command)
{
    return command == kSigmaWriteCommand || command == kSigmaReadCommand;
}

/// Judges the frame at the front from as many bytes as there are.
// uses-cert: stamp GOLD 1164-7591-008B-0084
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

// uses-cert: stamp GOLD 1E7D-03E9-3CAA-F559
SigmaRequest decodeWrite(Bytes frame)
{
    const Bytes data = frame.subspan(kSigmaHeaderBytes);
    return SigmaWrite{addressAt(frame, kSigmaWriteAddressAt),
        frame[kSigmaWriteChipAt],
        frame[kSigmaWriteSafeloadAt] == 0 ? SigmaWriteMode::Block
                                          : SigmaWriteMode::Safeload,
        {data.begin(), data.end()}};
}

// uses-cert: stamp GOLD 4EF3-42BC-9ACA-9706
SigmaRequest decodeRead(Bytes frame)
{
    return SigmaRead{addressAt(frame, kSigmaReadAddressAt),
        frame[kSigmaReadChipAt], lengthAt(frame, kSigmaReadLengthAt)};
}

}  // namespace

// uses-cert: stamp GOLD 270F-F68C-8E7F-53D6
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

// uses-cert: stamp GOLD 81C9-2862-EC15-8B36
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

// uses-cert: stamp GOLD 901D-0070-EAE8-D451
void SigmaFrameParser::drop()
{
    const FrameSize size = frontSize(pending_);
    if (size && *size) {
        pending_.erase(pending_.begin(),
            pending_.begin() + static_cast<std::ptrdiff_t>(**size));
        checkFront();
    }
}

// uses-cert: stamp GOLD 4E7A-4C24-F19E-AF14
std::expected<void, DspError> SigmaFrameParser::status() const
{
    if (refused_) {
        return std::unexpected(DspError::BadArgument);
    }
    return {};
}

// uses-cert: stamp GOLD 0F3F-A21D-087A-0819
void SigmaFrameParser::reset()
{
    pending_.clear();
    refused_ = false;
}

// uses-cert: stamp GOLD 17C0-89E2-9AC6-933D
void SigmaFrameParser::checkFront()
{
    if (!frontSize(pending_)) {
        refuse();
    }
}

// uses-cert: stamp GOLD 1C90-FAA1-1C76-0FD0
void SigmaFrameParser::refuse()
{
    pending_.clear();
    refused_ = true;
}

}  // namespace dsp
