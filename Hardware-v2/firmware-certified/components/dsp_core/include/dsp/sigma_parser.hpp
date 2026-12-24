// uses-cert: stamp-file GOLD 434E-91F0-A666-EB6E
/// @file
/// Incremental parser of the SigmaStudio+ requests. Pure.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "dsp/dsp_error.hpp"
#include "dsp/sigma_protocol.hpp"

namespace dsp {

/// Fed with arbitrary chunks, it offers the requests one at a time. An
/// unknown command, a wrong or oversize length, or more bytes than
/// kSigmaBufferBytes make it refuse all input until reset(). Take every
/// request (next, drop) after each feed: chunks of up to kSigmaReceiveBytes
/// then always fit. The buffer is reserved at the first feed.
// uses-cert: stamp GOLD 3A9E-ED0B-B722-26DA
class SigmaFrameParser {
public:
    /// Takes the next bytes of the stream.
    std::expected<void, DspError> feed(std::span<const std::uint8_t> chunk);

    /// The oldest complete request not yet dropped.
    [[nodiscard]] std::optional<SigmaRequest> next() const;

    /// Discards the request that next() offers, if there is one.
    void drop();

    /// DspError::BadArgument once the stream has been refused.
    [[nodiscard]] std::expected<void, DspError> status() const;

    /// Forgets the stream, ready for a new one.
    void reset();

private:
    /// Refuses the stream if the frame at the front can never be valid.
    void checkFront();
    void refuse();

    std::vector<std::uint8_t> pending_;
    bool refused_ = false;
};

}  // namespace dsp
